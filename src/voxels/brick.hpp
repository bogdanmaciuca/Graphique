#pragma once

#include <array>

constexpr auto VOXEL_WORLD_SIZE = 0.1f;

constexpr auto BRICK_SIZE = 32; // This includes the halo, so it's really 30
constexpr auto BRICK_VOXEL_NUM = BRICK_SIZE * BRICK_SIZE * BRICK_SIZE;

constexpr auto BRICK_WORLD_SIZE = (BRICK_SIZE - 2) * VOXEL_WORLD_SIZE;

struct Brick {
    std::array<i8, BRICK_VOXEL_NUM> density;
    std::array<u8, BRICK_VOXEL_NUM> type;
};

