#include "renderer.hpp"

Renderer::Renderer(SDL_GPUTextureFormat render_target_format) {
    m_depth_texture = GPUTextureEx::Create({
        .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        .usage  = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
    }, true).value();

    SDL_GPUColorTargetDescription color_target = {
        .format      = render_target_format,
        .blend_state = GenerateBlendState(BSC_ORDERED_TRANSPARENCY),
    };
    m_grid_pipeline = GPUGraphicsPipelineEx::Create("shaders/grid.glsl", {
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
        }
    }).value();
}

void Renderer::ProcessCameraInput(std::function<void(Camera& camera)> process_camera) {
    process_camera(m_camera);
}

void Renderer::RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height) {
    m_depth_texture.Resize(width, height);
    m_grid_pipeline.ReloadIfModified();

    SDL_GPUColorTargetInfo color_target = {
        .texture     = texture,
        .clear_color = SDL_FColor{0.2, 0.3, 0.4, 1.0},
        .load_op     = SDL_GPU_LOADOP_CLEAR,
        .cycle       = true,
    };
    auto render_pass = SDL_BeginGPURenderPass(command_buffer, &color_target, 1, nullptr);
    struct UBO {
        mat4 view_proj;
        vec3 cam_pos;
    } ubo{};
    ubo.view_proj = glm::perspective(glm::radians(70.0f), (float)width / height, 0.001f, 100.0f) * m_camera.GetViewMatrix();
    ubo.cam_pos   = m_camera.GetPosition();
    SDL_PushGPUVertexUniformData(command_buffer, 0, &ubo, sizeof(ubo));
    SDL_BindGPUGraphicsPipeline(render_pass, m_grid_pipeline.Get());
    SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);
    SDL_EndGPURenderPass(render_pass);
}

