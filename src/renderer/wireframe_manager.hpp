#pragma once
#include "asset/asset_manager.hpp"
#include "core/helpers/gpu.hpp"

// Generates and caches index buffers for drawing with the line primitive
struct WireframeManager {
    static std::optional<WireframeManager> Create(AssetManager& asset_manager);
    std::optional<std::tuple<GPUBuffer&, u32>> Get(const GPUBuffer& tri_buffer, u32 tri_indiecs_num);
private:
    struct IndexBuffer {
        GPUBuffer buffer;
        u32       indices_num;
    };
    std::flat_map<SDL_GPUBuffer*, IndexBuffer> m_buffers;

    AssetRef<GPUComputePipelineEx> m_compute;
};

