#include "renderer.hpp"

Renderer::Renderer(SDL_GPUTextureFormat render_target_format) {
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

    GridVSUniform grid_uniform = { .view_proj = projection * view, .cam_pos = m_camera.GetPosition() };
    m_grid_pipeline.PushVSUniform(command_buffer, "Camera", grid_uniform);
    SDL_BindGPUGraphicsPipeline(render_pass, m_grid_pipeline.Get());
    SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);

    SDL_EndGPURenderPass(render_pass);
}

