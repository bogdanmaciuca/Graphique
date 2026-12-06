#include "renderer.hpp"

#include "camera.hpp"
#include "core/helpers.hpp"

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

#define SUBSECTION(title, add_flags, body)                   \
    do {                                                     \
        if (ImGui::TreeNodeEx((title), flags | (add_flags))) { \
            body                                             \
            ImGui::TreePop();                                \
        }                                                    \
    } while (0)

    SUBSECTION("Renderer", 0, {
        SUBSECTION("FOV", 0, {
            ImGui::DragFloat("FOV###FOV_Slider", &m_fov, 1.0f, m_fov_min, m_fov_max, "%.0f");

            ImGui::InputFloat("FOV min", &m_fov_min, 0.0f, 0.0f, "%.0f");
            m_fov_min = glm::clamp(m_fov_min, 10.0f, 70.0f);

            ImGui::InputFloat("FOV max", &m_fov_max, 0.0f, 0.0f, "%.0f");
            m_fov_max = glm::clamp(m_fov_max, 70.0f, 120.0f);
        });
        SUBSECTION("Grid", 0, {
            ImGui::ColorEdit4("Line color", &m_grid_settings.line_color.x);
            ImGui::DragFloat("Line width", &m_grid_settings.line_width, 0.1f, 0.01f, 4.0f);
            ImGui::DragFloat("Line fade near", &m_grid_settings.line_fade_near, 0.01f, 0.0f, 1.0f);
            ImGui::DragFloat("Line fade far", &m_grid_settings.line_fade_far, 0.01f, 0.1f, 12.8f);

            ImGui::ColorEdit4("Point color", &m_grid_settings.point_color.x);
            ImGui::DragFloat("Point radius", &m_grid_settings.point_radius, 0.01f, 1.0f, 8.0f);
            ImGui::DragFloat("Point fade near", &m_grid_settings.point_fade_near, 0.01f, 0.0f, 1.0f);
            ImGui::DragFloat("Point fade far", &m_grid_settings.point_fade_far, 0.01f, 0.1f, 6.4f);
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

