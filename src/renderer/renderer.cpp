#include "renderer.hpp"

#include "camera.hpp"
#include "core/helpers.hpp"
#include "core/log.hpp"

Renderer::Renderer(SDL_GPUTextureFormat render_target_format) {
    m_voxel_transfer_buffer = GPUTransferBufferEx::Create({
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size  = 1024 * 1024,
    }).value();

    // Depth texture
    m_depth_texture = GPUTextureEx::Create({
        .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        .usage  = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
    }, true).value();

    // Grid pipeline
    SDL_GPUColorTargetDescription color_target = {
        .format      = render_target_format,
        .blend_state = GenerateBlendState(BSC_ORDERED_TRANSPARENCY),
    };
    m_grid_pipeline = GPUGraphicsPipelineEx::Create("shaders/grid.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = false,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        }
    }).value();

    // Raymarching pipeline
    m_raymarch_pipeline = GPUGraphicsPipelineEx::Create("shaders/raymarch.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        }
    }).value();

    // Meshed voxel pipeline
    m_voxel_pipeline = GPUGraphicsPipelineEx::Create("shaders/voxel.glsl", {
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .rasterizer_state = {
            .fill_mode  = SDL_GPU_FILLMODE_FILL,
            .cull_mode  = SDL_GPU_CULLMODE_NONE,
            .front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE,
        },
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        }
    }).value();
}

bool Renderer::UploadVoxelMesh(
    SDL_GPUCommandBuffer* command_buffer,
    std::span<const Mesher::Vertex> vertices,
    std::span<const u32> indices
) {
    if (vertices.empty() || indices.empty()) {
        m_voxel_index_count = 0;
        return false;
    }

    auto vertex_buffer = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size  = static_cast<u32>(vertices.size() * sizeof(Mesher::Vertex)),
    });
    if (!vertex_buffer) {
        LogError("Could not create voxel mesh vertex buffer");
        return false;
    }

    auto index_buffer = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_INDEX,
        .size  = static_cast<u32>(indices.size() * sizeof(u32)),
    });
    if (!index_buffer) {
        LogError("Could not create voxel mesh index buffer");
        return false;
    }

    m_voxel_vertex_buffer = std::move(vertex_buffer.value());
    m_voxel_index_buffer  = std::move(index_buffer.value());

    m_voxel_transfer_buffer.CopyAndUpload(
        command_buffer,
        {
            GPUTransferBufferEx::Data{
                .src_ptr  = const_cast<Mesher::Vertex*>(vertices.data()),
                .src_size = vertices.size() * sizeof(Mesher::Vertex),
                .buffer   = m_voxel_vertex_buffer.get(),
            },
            GPUTransferBufferEx::Data{
                .src_ptr  = const_cast<u32*>(indices.data()),
                .src_size = indices.size() * sizeof(u32),
                .buffer   = m_voxel_index_buffer.get(),
            },
        }
    );

    m_voxel_index_count = static_cast<u32>(indices.size());
    return true;
}

void Renderer::ProcessCameraInput(std::function<void(Camera& camera)> process_camera) {
    process_camera(m_camera);
}

void Renderer::ModifyFOV(float delta) {
    m_fov += delta;
}

void Renderer::ImGuiSection() {
    if (ImGui::CollapsingHeader("Renderer")) {
        ImGui::SliderFloat("FOV", &m_fov, m_fov_min, m_fov_max, "%.0f");
        m_fov = glm::clamp(m_fov, m_fov_min, m_fov_max);

        ImGui::InputFloat("FOV min", &m_fov_min, 0.0f, 0.0f, "%.0f");
        m_fov_min = glm::clamp(m_fov_min, 10.0f, 70.0f);

        ImGui::InputFloat("FOV max", &m_fov_max, 0.0f, 0.0f, "%.0f");
        m_fov_max = glm::clamp(m_fov_max, 70.0f, 120.0f);
    }
}

void Renderer::RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height) {
    m_depth_texture.Resize(width, height);
    m_grid_pipeline.ReloadIfModified();
    m_raymarch_pipeline.ReloadIfModified();
    m_voxel_pipeline.ReloadIfModified();

    mat4 projection = glm::perspective(glm::radians(m_fov), (float)width / height, m_near, m_far);
    mat4 view = m_camera.GetViewMatrix();

    auto render_pass = BeginGPURenderPass(command_buffer, texture, true, m_depth_texture.Get());

    RaymarchFSUniform raymarch_uniform = {
        .inv_proj   = glm::inverse(projection),
        .inv_view   = glm::inverse(view),
        .view_proj  = projection * view,
    };
    m_raymarch_pipeline.PushFSUniform(command_buffer, "Camera", raymarch_uniform);
    SDL_BindGPUGraphicsPipeline(render_pass, m_raymarch_pipeline.Get());
    SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);

    if (m_voxel_index_count > 0) {
        const mat4 model =
            glm::translate(mat4(1.0f), vec3(-BRICK_WORLD_SIZE * 0.5f)) *
            glm::scale(mat4(1.0f), vec3(VOXEL_WORLD_SIZE));

        VoxelVSUniform voxel_uniform = {
            .view_proj = projection * view,
            .model     = model,
        };
        m_voxel_pipeline.PushVSUniform(command_buffer, "VoxelCamera", voxel_uniform);
        SDL_BindGPUGraphicsPipeline(render_pass, m_voxel_pipeline.Get());

        SDL_GPUBufferBinding vertex_binding = {
            .buffer = m_voxel_vertex_buffer.get(),
            .offset = 0,
        };
        SDL_BindGPUVertexBuffers(render_pass, 0, &vertex_binding, 1);

        SDL_GPUBufferBinding index_binding = {
            .buffer = m_voxel_index_buffer.get(),
            .offset = 0,
        };
        SDL_BindGPUIndexBuffer(render_pass, &index_binding, SDL_GPU_INDEXELEMENTSIZE_32BIT);

        SDL_DrawGPUIndexedPrimitives(render_pass, m_voxel_index_count, 1, 0, 0, 0);
    }

    GridVSUniform grid_uniform = { .view_proj = projection * view, .cam_pos = m_camera.GetPosition() };
    m_grid_pipeline.PushVSUniform(command_buffer, "Camera", grid_uniform);
    SDL_BindGPUGraphicsPipeline(render_pass, m_grid_pipeline.Get());
    SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);

    SDL_EndGPURenderPass(render_pass);
}

