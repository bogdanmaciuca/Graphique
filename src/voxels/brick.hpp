#pragma once

#include <array>

constexpr auto VOXEL_WORLD_SIZE = 0.1f;

// Brick size is 15x15x15 but with the necessary padding it becomes 16x16x16
constexpr auto BRICK_SIZE = 16;
constexpr auto BRICK_VOXEL_NUM = BRICK_SIZE * BRICK_SIZE * BRICK_SIZE;

constexpr auto BRICK_WORLD_SIZE = (BRICK_SIZE - 1) * VOXEL_WORLD_SIZE;

struct Brick {
    std::array<i8, BRICK_VOXEL_NUM> density{};
    std::array<u8, BRICK_VOXEL_NUM> type{};
};
