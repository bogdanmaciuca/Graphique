#pragma once
#include "brick.hpp"

constexpr i32 MESH_CELL_SIZE = BRICK_SIZE - 1;
constexpr i32 MESH_CELL_STRIDE_Y = MESH_CELL_SIZE;
constexpr i32 MESH_CELL_STRIDE_Z = MESH_CELL_SIZE * MESH_CELL_SIZE;
constexpr i32 MESH_CELL_COUNT = MESH_CELL_SIZE * MESH_CELL_SIZE * MESH_CELL_SIZE;

struct Mesher {
    struct Vertex {
        vec3 pos;
    };

    Mesher();

    void Mesh(const Brick& brick);

    const auto& GetVertices() { return m_vertices; }
    const auto& GetIndices() { return m_indices; }
private:
    std::vector<Vertex> m_vertices;
    std::vector<u32>    m_indices;
    std::array<u32, MESH_CELL_COUNT> m_cell_vertices{};
};
