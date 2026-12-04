#pragma once
#include "brick.hpp"

enum CSGType {
    CSGT_ADD,
    CSGT_SUB,
};

struct CSGSphere {
    vec3    pos;
    float   radius;
    CSGType type;
};

using CSGOperation = std::variant<CSGSphere>;

struct BrickMap {
    static constexpr u32 EMPTY = std::numeric_limits<u32>::max();

    BrickMap(ivec3 size) : m_size(size) {}

    // Push operation to the pending queue. Does not modify voxels
    void PushPendingOperation(const CSGOperation& op);

    // Apply first pending operation in the queue and pop it
    CSGOperation PopPendingOperation();

    // Apply all pending operations to the voxels
    void FlushPendingOperations();

    // Remove all pending operations
    void ClearPendingOperations();

    // Reset all voxels to zero
    void ResetVoxels();
private:
    // Number of bricks per axis
    ivec3 m_size;

    // Stores indices into `m_bricks` or `EMPTY`
    std::vector<u32> m_sparse;
    // Dense array of brick data
    std::vector<Brick> m_bricks;

    // Operations that are taken into account when meshing but that have not
    // yet been applied to the voxels
    std::queue<CSGOperation> m_pending_operations;
};

