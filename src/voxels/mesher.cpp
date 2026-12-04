#include "mesher.hpp"

#include <array>
#include <bit>

#if defined(__SSE2__)
#include <emmintrin.h>
#endif

namespace {

constexpr i32 STRIDE_Y = BRICK_SIZE;
constexpr i32 STRIDE_Z = BRICK_SIZE * BRICK_SIZE;

constexpr std::array<u16, 256> EDGE_TABLE = {
    0x000, 0x109, 0x203, 0x30a, 0x406, 0x50f, 0x605, 0x70c,
    0x80c, 0x905, 0xa0f, 0xb06, 0xc0a, 0xd03, 0xe09, 0xf00,
    0x190, 0x099, 0x393, 0x29a, 0x596, 0x49f, 0x795, 0x69c,
    0x99c, 0x895, 0xb9f, 0xa96, 0xd9a, 0xc93, 0xf99, 0xe90,
    0x230, 0x339, 0x033, 0x13a, 0x636, 0x73f, 0x435, 0x53c,
    0xa3c, 0xb35, 0x83f, 0x936, 0xe3a, 0xf33, 0xc39, 0xd30,
    0x3a0, 0x2a9, 0x1a3, 0x0aa, 0x7a6, 0x6af, 0x5a5, 0x4ac,
    0xbac, 0xaa5, 0x9af, 0x8a6, 0xfaa, 0xea3, 0xda9, 0xca0,
    0x460, 0x569, 0x663, 0x76a, 0x066, 0x16f, 0x265, 0x36c,
    0xc6c, 0xd65, 0xe6f, 0xf66, 0x86a, 0x963, 0xa69, 0xb60,
    0x5f0, 0x4f9, 0x7f3, 0x6fa, 0x1f6, 0x0ff, 0x3f5, 0x2fc,
    0xdfc, 0xcf5, 0xfff, 0xef6, 0x9fa, 0x8f3, 0xbf9, 0xaf0,
    0x650, 0x759, 0x453, 0x55a, 0x256, 0x35f, 0x055, 0x15c,
    0xe5c, 0xf55, 0xc5f, 0xd56, 0xa5a, 0xb53, 0x859, 0x950,
    0x7c0, 0x6c9, 0x5c3, 0x4ca, 0x3c6, 0x2cf, 0x1c5, 0x0cc,
    0xfcc, 0xec5, 0xdcf, 0xcc6, 0xbca, 0xac3, 0x9c9, 0x8c0,
    0x8c0, 0x9c9, 0xac3, 0xbca, 0xcc6, 0xdcf, 0xec5, 0xfcc,
    0x0cc, 0x1c5, 0x2cf, 0x3c6, 0x4ca, 0x5c3, 0x6c9, 0x7c0,
    0x950, 0x859, 0xb53, 0xa5a, 0xd56, 0xc5f, 0xf55, 0xe5c,
    0x15c, 0x055, 0x35f, 0x256, 0x55a, 0x453, 0x759, 0x650,
    0xaf0, 0xbf9, 0x8f3, 0x9fa, 0xef6, 0xfff, 0xcf5, 0xdfc,
    0x2fc, 0x3f5, 0x0ff, 0x1f6, 0x6fa, 0x7f3, 0x4f9, 0x5f0,
    0xb60, 0xa69, 0x963, 0x86a, 0xf66, 0xe6f, 0xd65, 0xc6c,
    0x36c, 0x265, 0x16f, 0x066, 0x76a, 0x663, 0x569, 0x460,
    0xca0, 0xda9, 0xea3, 0xfaa, 0x8a6, 0x9af, 0xaa5, 0xbac,
    0x4ac, 0x5a5, 0x6af, 0x7a6, 0x0aa, 0x1a3, 0x2a9, 0x3a0,
    0xd30, 0xc39, 0xf33, 0xe3a, 0x936, 0x83f, 0xb35, 0xa3c,
    0x53c, 0x435, 0x73f, 0x636, 0x13a, 0x033, 0x339, 0x230,
    0xe90, 0xf99, 0xc93, 0xd9a, 0xa96, 0xb9f, 0x895, 0x99c,
    0x69c, 0x795, 0x49f, 0x596, 0x29a, 0x393, 0x099, 0x190,
    0xf00, 0xe09, 0xd03, 0xc0a, 0xb06, 0xa0f, 0x905, 0x80c,
    0x70c, 0x605, 0x50f, 0x406, 0x30a, 0x203, 0x109, 0x000,
};

constexpr u8 CORNER_OFFSETS[8][3] = {
    {0, 0, 0},
    {1, 0, 0},
    {1, 1, 0},
    {0, 1, 0},
    {0, 0, 1},
    {1, 0, 1},
    {1, 1, 1},
    {0, 1, 1},
};

constexpr u8 EDGE_CORNERS[12][2] = {
    {0, 1},
    {1, 2},
    {2, 3},
    {3, 0},
    {4, 5},
    {5, 6},
    {6, 7},
    {7, 4},
    {0, 4},
    {1, 5},
    {2, 6},
    {3, 7},
};

u16 SolidRowMask(const i8* row) {
#if defined(__SSE2__)
    const __m128i values = _mm_loadu_si128(reinterpret_cast<const __m128i*>(row));
    const __m128i non_negative = _mm_cmpgt_epi8(values, _mm_set1_epi8(-1));
    return static_cast<u16>(_mm_movemask_epi8(non_negative));
#else
    u16 mask = 0;
    for (i32 x = 0; x < BRICK_SIZE; x++) {
        mask |= static_cast<u16>(row[x] >= 0) << x;
    }
    return mask;
#endif
}

vec3 EdgeCrossing(u8 edge, const std::array<i8, 8>& density) {
    const u8 c0 = EDGE_CORNERS[edge][0];
    const u8 c1 = EDGE_CORNERS[edge][1];

    const vec3 p0(
        CORNER_OFFSETS[c0][0],
        CORNER_OFFSETS[c0][1],
        CORNER_OFFSETS[c0][2]
    );
    const vec3 p1(
        CORNER_OFFSETS[c1][0],
        CORNER_OFFSETS[c1][1],
        CORNER_OFFSETS[c1][2]
    );
    const f32 d0 = static_cast<f32>(density[c0]);
    const f32 d1 = static_cast<f32>(density[c1]);
    const f32 t = d0 / (d0 - d1);

    return p0 + t * (p1 - p0);
}

vec3 AverageCrossings(u16 edges, const std::array<i8, 8>& density) {
    vec3 sum(0.0f);
    u32 count = 0;

    while (edges) {
        const u8 edge = static_cast<u8>(std::countr_zero(edges));
        edges = static_cast<u16>(edges & (edges - 1));
        sum += EdgeCrossing(edge, density);
        count++;
    }

    return sum / static_cast<f32>(count);
}

void PushFace(
    std::vector<u32>& indices,
    u32 i0, u32 i1, u32 i2, u32 i3, bool reversed
) {
    if (reversed) {
        indices.push_back(i3);
        indices.push_back(i2);
        indices.push_back(i0);
        indices.push_back(i2);
        indices.push_back(i1);
        indices.push_back(i0);
    }
    else {
        indices.push_back(i0);
        indices.push_back(i1);
        indices.push_back(i2);
        indices.push_back(i0);
        indices.push_back(i2);
        indices.push_back(i3);
    }
}

u32 CellIndex(const std::array<u32, MESH_CELL_COUNT>& cell_vertices, i32 x, i32 y, i32 z) {
    return cell_vertices[z * MESH_CELL_STRIDE_Z + y * MESH_CELL_STRIDE_Y + x];
}

} // namespace

Mesher::Mesher() {
    m_vertices.reserve(MESH_CELL_COUNT);
    m_indices.reserve(6 * MESH_CELL_COUNT);
}

void Mesher::Mesh(const Brick& brick) {
    m_vertices.clear();
    m_indices.clear();
    m_cell_vertices.fill(~u32{0});

    std::array<u16, BRICK_SIZE * BRICK_SIZE> solid;
    for (i32 z = 0; z < BRICK_SIZE; z++) {
        for (i32 y = 0; y < BRICK_SIZE; y++) {
            solid[z * BRICK_SIZE + y] = SolidRowMask(&brick.density[z * STRIDE_Z + y * STRIDE_Y]);
        }
    }

    for (i32 z = 0; z < MESH_CELL_SIZE; z++) {
        for (i32 y = 0; y < MESH_CELL_SIZE; y++) {
            const u16 c0 = solid[z * BRICK_SIZE + y];
            const u16 c1 = c0 >> 1;
            const u16 c3 = solid[z * BRICK_SIZE + y + 1];
            const u16 c2 = c3 >> 1;
            const u16 c4 = solid[(z + 1) * BRICK_SIZE + y];
            const u16 c5 = c4 >> 1;
            const u16 c7 = solid[(z + 1) * BRICK_SIZE + y + 1];
            const u16 c6 = c7 >> 1;

            const u16 e0  = c0 ^ c1;
            const u16 e1  = c1 ^ c2;
            const u16 e2  = c2 ^ c3;
            const u16 e3  = c3 ^ c0;
            const u16 e4  = c4 ^ c5;
            const u16 e5  = c5 ^ c6;
            const u16 e6  = c6 ^ c7;
            const u16 e7  = c7 ^ c4;
            const u16 e8  = c0 ^ c4;
            const u16 e9  = c1 ^ c5;
            const u16 e10 = c2 ^ c6;
            const u16 e11 = c3 ^ c7;

            u16 active =
                (e0 | e1 | e2 | e3 | e4 | e5 | e6 | e7 | e8 | e9 | e10 | e11) &
                0x7FFF;

            const i8* row00 = &brick.density[z * STRIDE_Z + y * STRIDE_Y];
            const i8* row01 = row00 + STRIDE_Y;
            const i8* row10 = &brick.density[(z + 1) * STRIDE_Z + y * STRIDE_Y];
            const i8* row11 = row10 + STRIDE_Y;

            while (active) {
                const i32 x = std::countr_zero(active);
                active = static_cast<u16>(active & (active - 1));

                const u8 corner_mask = static_cast<u8>(
                    ((c0 >> x) & 1) |
                    (((c1 >> x) & 1) << 1) |
                    (((c2 >> x) & 1) << 2) |
                    (((c3 >> x) & 1) << 3) |
                    (((c4 >> x) & 1) << 4) |
                    (((c5 >> x) & 1) << 5) |
                    (((c6 >> x) & 1) << 6) |
                    (((c7 >> x) & 1) << 7)
                );

                const std::array<i8, 8> density = {
                    row00[x],
                    row00[x + 1],
                    row01[x + 1],
                    row01[x],
                    row10[x],
                    row10[x + 1],
                    row11[x + 1],
                    row11[x],
                };

                const u16 edges = EDGE_TABLE[corner_mask];

                vec3 position = AverageCrossings(edges, density);
                position += vec3(x, y, z);

                const u32 vertex_index = static_cast<u32>(m_vertices.size());
                m_vertices.push_back({ .pos = position });
                m_cell_vertices[z * MESH_CELL_STRIDE_Z + y * MESH_CELL_STRIDE_Y + x] = vertex_index;

                if (x == 0 || y == 0 || z == 0) {
                    continue;
                }

                const bool solid0 = ((c0 >> x) & 1) != 0;

                // Oz
                if ((e8 >> x) & 1) {
                    PushFace(
                        m_indices,
                        CellIndex(m_cell_vertices, x - 1, y - 1, z),
                        CellIndex(m_cell_vertices, x,     y - 1, z),
                        CellIndex(m_cell_vertices, x,     y,     z),
                        CellIndex(m_cell_vertices, x - 1, y,     z),
                        solid0
                    );
                }

                // Oy
                if ((e3 >> x) & 1) {
                    PushFace(
                        m_indices,
                        CellIndex(m_cell_vertices, x - 1, y, z - 1),
                        CellIndex(m_cell_vertices, x,     y, z - 1),
                        CellIndex(m_cell_vertices, x,     y, z),
                        CellIndex(m_cell_vertices, x - 1, y, z),
                        ((c3 >> x) & 1) != 0
                    );
                }

                // Ox
                if ((e0 >> x) & 1) {
                    PushFace(
                        m_indices,
                        CellIndex(m_cell_vertices, x, y - 1, z - 1),
                        CellIndex(m_cell_vertices, x, y,     z - 1),
                        CellIndex(m_cell_vertices, x, y,     z),
                        CellIndex(m_cell_vertices, x, y - 1, z),
                        solid0
                    );
                }
            }
        }
    }
}
