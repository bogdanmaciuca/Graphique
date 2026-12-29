#pragma once
#include "asset/asset_manager.hpp"
#include "core/helpers/gpu.hpp"

struct Voxelizer {
    static std::optional<Voxelizer> Create(AssetManager& asset_manager, SDL_GPUTextureFormat color_target_format, SDL_GPUTextureFormat depth_target_format);

    void GenerateImGui();
    void Voxelize(SDL_GPUCommandBuffer* command_buffer, const RenderList& render_list, vec3 clipmap_center);
    void RenderVoxels(SDL_GPURenderPass* render_pass);
private:
    GPUTextureEx                    m_clipmap;
    AssetRef<GPUGraphicsPipelineEx> m_pipeline;
    GPUTextureEx                    m_color_target; // Dummy
    ivec3                           m_clipmap_size;
    float                           m_voxel_world_size;
    AssetRef<GPUGraphicsPipelineEx> m_raymarch_pipeline;
};

