#include "voxelizer.hpp"

std::optional<Voxelizer> Voxelizer::Create(AssetManager& asset_manager, SDL_GPUTextureFormat color_target_format, SDL_GPUTextureFormat depth_target_format) {
    Voxelizer v;

    // 3D texture
    auto clipmap_opt = GPUTextureEx::Create({
        .type                 = SDL_GPU_TEXTURETYPE_3D,
        .format               = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage                = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_GRAPHICS_STORAGE_READ,
        .width                = static_cast<u32>(v.m_clipmap_size.x),
        .height               = static_cast<u32>(v.m_clipmap_size.y),
        .layer_count_or_depth = static_cast<u32>(v.m_clipmap_size.z),
        .num_levels           = 1,
    });
    if (!clipmap_opt) {
        return std::nullopt;
    }
    v.m_clipmap = std::move(*clipmap_opt);

    // Voxelize pipeline
    SDL_GPUColorTargetDescription color_target = {
        .format = v.m_clipmap.GetFormat(),
    };
    auto pipeline_opt = asset_manager.LoadGraphicsPipeline("shaders/voxelize.glsl", {
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
        },
    });
    if (!pipeline_opt) {
        return std::nullopt;
    }
    v.m_pipeline = pipeline_opt.value();

    // Raymarch pipeline
    color_target = {
        .format      = color_target_format,
        .blend_state = GenerateBlendState(BSC_ORDERED_TRANSPARENCY),
    };
    pipeline_opt = asset_manager.LoadGraphicsPipeline("shaders/raymarch_voxels.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = false,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = depth_target_format,
            .has_depth_stencil_target  = true,
        }
    });

    return v;
}

void Voxelizer::Voxelize(SDL_GPUCommandBuffer* command_buffer, const RenderList& render_list, vec3 clipmap_center) {
    m_clipmap.EnsureSize(m_clipmap_size.x, m_clipmap_size.y, m_clipmap_size.z);

    SDL_GPUColorTargetInfo color_target = {
        .texture  = m_color_target.Get(),
        .load_op  = SDL_GPU_LOADOP_CLEAR,
        .store_op = SDL_GPU_STOREOP_STORE,
        .cycle    = true,
    };
    std::array texture_bindings = {
        SDL_GPUStorageTextureReadWriteBinding{
            .texture = m_clipmap.Get(),
            .cycle   = true
        }
    };
    SDL_GPUTimestampInfo timestamp;
    SDL_GPURenderPassInfo render_pass_info = {
        .color_target_infos                              = &color_target,
        .num_color_targets                               = 1,
        .readwrite_fragment_storage_texture_bindings     = texture_bindings.data(),
        .num_readwrite_fragment_storage_texture_bindings = texture_bindings.size(),
        .timestamp_info                                  = &timestamp
    };
    auto* render_pass = SDL_BeginGPURenderPass2(command_buffer, &render_pass_info);
    assert(render_pass != nullptr);

    struct VSClipmap {
        vec3  clipmap_center;
        f32   _pad1;
        vec3  clipmap_size;
        float voxel_world_size;
    };
    m_pipeline->PushVSUniform(command_buffer, "Clipmap", VSClipmap{
        .clipmap_center   = clipmap_center,
        .clipmap_size     = m_clipmap_size,
        .voxel_world_size = m_voxel_world_size
    });

    SDL_BindGPUGraphicsPipeline(render_pass, m_pipeline->Get());
    render_list.View({ RCF_VXGI }, [&](const RenderCommand& command) {
        m_pipeline->PushVSUniform(command_buffer, "Transform", command.transform);
        BindGPUVertexStorageBuffers(render_pass, { command.vertex_buffer, command.index_buffer });
        SDL_DrawGPUPrimitives(render_pass, command.indices_num, 1, 0, 0);
    });

    SDL_EndGPURenderPass(render_pass);
}

void Voxelizer::RenderVoxels(SDL_GPURenderPass* render_pass) {

}

