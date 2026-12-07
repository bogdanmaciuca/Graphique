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
}

void Renderer::ProcessCameraInput(std::function<void(Camera& camera)> process_camera) {
    process_camera(m_camera);
}

void Renderer::ModifyFOV(float delta) {
    m_fov += delta;
}

mat4 Renderer::GetViewMatrix() const {
    return m_camera.GetViewMatrix();
}

mat4 Renderer::GetProjectionMatrix(u32 width, u32 height) const {
    return glm::perspective(glm::radians(m_fov), static_cast<f32>(width) / height, m_near, m_far);
}

void Renderer::ImGuiSection() {
    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_Framed |
        ImGuiTreeNodeFlags_SpanFullWidth;

#define SUBSECTION(title, add_flags, body)                     \
    do {                                                       \
        if (ImGui::TreeNodeEx((title), flags | (add_flags))) { \
            body                                               \
            ImGui::TreePop();                                  \
        }                                                      \
    } while (0)

    SUBSECTION("Renderer", 0, {
        GenerateImGuiFor<true>(*this);
        SUBSECTION("Grid", 0, {
            GenerateImGuiFor(m_grid_settings);
        });
    });
}

void Renderer::RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height) {
    m_depth_texture.Resize(width, height);
    m_grid_pipeline.ReloadIfModified();

    mat4 projection = glm::perspective(glm::radians(m_fov), (float)width / height, m_near, m_far);
    mat4 view = m_camera.GetViewMatrix();

    auto render_pass = BeginGPURenderPass(command_buffer, texture, true, m_depth_texture.Get());

    m_grid_pipeline.PushFSUniform(command_buffer, "Camera", GridFSCamera{
        .inv_view_proj = glm::inverse(projection * view),
        .view_proj     = projection * view,
        .camera_pos    = m_camera.GetPosition(),
        .resolution    = vec2(width, height)
    });
    m_grid_pipeline.PushFSUniform(command_buffer, "Settings", m_grid_settings);
    SDL_BindGPUGraphicsPipeline(render_pass, m_grid_pipeline.Get());
    SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);

    SDL_EndGPURenderPass(render_pass);
}

