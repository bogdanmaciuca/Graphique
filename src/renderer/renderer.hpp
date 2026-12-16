#pragma once

#include "asset/asset_manager.hpp"
#include "camera.hpp"
#include "core/helpers/gpu.hpp"
#include "core/helpers/imgui.hpp"

struct RenderObject {
    const Model* model = nullptr;
    mat4         transform;
};

struct Renderer {
    Renderer(AssetManager& asset_manager, SDL_GPUTextureFormat render_target_format);

    void ProcessCameraInput(std::function<void(Camera& camera)> process_camera);
    void ModifyFOV(float delta);

    void PushObject(const RenderObject& object);

    void ImGuiSection();
    void RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height);
private:
    SDL_GPUTextureFormat m_render_target_format;

    // Camera
    Camera m_camera = Camera(vec3(0.0f, 0.0f, 3.0f));

    // Perspective
    [[=IGEnable, =IGRange(20.0f, 130.0f)]]
    float m_fov  = 77.0f; // Degrees
    [[=IGEnable, =IGRange(0.001f, 0.1f)]]
    float m_near = 0.01f;
    [[=IGEnable, =IGRange(10.0f, 500.0f)]]
    float m_far  = 100.0f;

    // Depth texture
    GPUTextureEx m_depth_texture;

    // Grid
    struct GridFSCamera {
        mat4 inv_view_proj;
        mat4 view_proj;
        vec3 camera_pos;
        float padding;
        vec2 resolution;
    };
    struct GridFSSettings {
        [[=IGColor4]]
        vec4  line_color       = vec4(0.8f, 0.6f, 0.4f, 1.0f);

        float line_width       = 0.5f;
        float line_fade_near   = 0.25f;
        float line_fade_far    = 6.4f;

        [[=IGIgnore]]
        float padding;

        [[=IGColor4]]
        vec4  point_color      = vec4(1);

        float point_radius     = 1.0f;
        float point_fade_near  = 0.25f;
        float point_fade_far   = 3.0f;
    };
    GridFSSettings                  m_grid_settings;
    AssetRef<GPUGraphicsPipelineEx> m_grid_pipeline;

    // Models (per frame)
    std::vector<const RenderObject*> m_objects;
    AssetRef<GPUGraphicsPipelineEx>  m_object_pipeline;
    GPUSampler                       m_object_sampler;

};

