#pragma once

// Surface is at density = 128 (0b10000000). This way checking if a point is
// above or below the surface is still a bit check and it is also more
// intuitive than i8 with negative densities


constexpr auto VX_BRICK_SIZE = 30;
constexpr auto VX_BRICK_VOXEL_NUM = VX_BRICK_SIZE * VX_BRICK_SIZE * VX_BRICK_SIZE;

constexpr auto VX_SPACING = 0.1f;
constexpr auto VX_BRICK_SPACING = VX_BRICK_SIZE * VX_SPACING;

using VxDensity = u8;
constexpr VxDensity VX_SURFACE_DENSITY = 0b10000000;

enum VxType {
    VT_DIRT,
    VT_STONE,
};

// How many different voxel types are allowed in one brick
constexpr size_t VX_PALETTE_SIZE = 256;

// SoA container for a voxel brick (chunk)
struct Brick {
    std::array<VxDensity, VX_BRICK_VOXEL_NUM> density;
    std::array<u8,        VX_BRICK_VOXEL_NUM> type; // Stores indices into `palette`
    std::array<VxType,    VX_PALETTE_SIZE>    palette;
};

