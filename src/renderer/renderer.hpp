#pragma once

#include "asset/asset_manager.hpp"
#include "camera.hpp"
#include "core/helpers/gpu.hpp"
#include "core/helpers/imgui.hpp"
#include "render_list.hpp"
#include "wireframe_manager.hpp"

struct Renderer {
    Renderer(AssetManager& asset_manager, SDL_GPUTextureFormat render_target_format);

    void ProcessCameraInput(std::function<void(Camera& camera)> process_camera);
    void ModifyFOV(float delta);

    // Appends to the current frame render list. On RenderFrame, the render list is flushed
    void PushRenderList(const RenderList& list);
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
    GPUSampler   m_depth_sampler;

    // Grid
    struct GridFSCamera {
        mat4 inv_view_proj;
        mat4 view_proj;
        vec3 camera_pos;
        f32  padding;
        vec2 resolution;
    };
    struct GridFSSettings {
        [[=IGColor4]]
        vec4 line_color      =   vec4(0.8f, 0.6f, 0.4f, 1.0f);
        f32  line_width      =   0.5f;
        f32  line_fade_near  =   0.25f;
        f32  line_fade_far   =   6.4f;
        [[=IGIgnore]]
        f32 padding;
        [[=IGColor4]]
        vec4 point_color     =   vec4(1.0f);
        f32  point_radius    =   1.0f;
        f32  point_fade_near =   0.25f;
        f32  point_fade_far  =   3.0f;
    };
    GridFSSettings                  m_grid_settings;
    AssetRef<GPUGraphicsPipelineEx> m_grid_pipeline;

    RenderList m_render_list;

    // Mesh rendering
    AssetRef<GPUGraphicsPipelineEx>  m_mesh_pipeline;
    GPUSampler                       m_mesh_sampler;

    // Normals rendering
    [[=IGEnable]]
    struct Normals {
        struct VSCamera {
            mat4 view_proj;
            vec3 cam_pos;
        };
        struct VSSettings {
            [[=IGIgnore]]
            vec2 resolution;
            [[=IGRange(0.0, 5.0)]]
            f32  width  = 1.5f; // Pixels
            [[=IGRange(0.0, 0.2)]]
            f32  height = 0.02f; // World units
        };

        // With `enable = true`, render commands which have the `RCF_NORMALS`
        // flag will render their normals. With `enable = false`, no commands
        // will render normals
        bool       enable = VX_DEBUG;
        [[=IGFlat]]
        VSSettings settings;
        [[=IGColor4]]
        vec4       color = vec4(0.2, 0.95, 0.2, 0.5);

        [[=IGIgnore]]
        AssetRef<GPUGraphicsPipelineEx> pipeline;
    } m_normals;

    // Vertices rendering
    [[=IGEnable]]
    struct Points {
        struct VSCamera {
            mat4 view_proj;
            vec3 cam_pos;
        };

        struct VSSettings {
            [[=IGIgnore]]
            vec2 resolution;
            [[=IGRange(0.0, 10.0)]]
            f32 size = 3.0f; // Pixels
        };

        // See `m_normals.enable`
        bool enable = VX_DEBUG;
        [[=IGFlat]]
        VSSettings settings;
        [[=IGColor4]]
        vec4 color = vec4(0.2, 0.2, 0.95, 0.7);

        [[=IGIgnore]]
        AssetRef<GPUGraphicsPipelineEx> pipeline;
    } m_points;

    // Wireframe rendering
    struct Wireframe {
        bool enable = VX_DEBUG;
        vec4 color  = vec4(0.0, 0.0, 0.0, 1.0);

        WireframeManager                manager;
        AssetRef<GPUGraphicsPipelineEx> pipeline;
    } m_wireframe;

    // Sprites
    AssetRef<GPUGraphicsPipelineEx> m_sprite_pipeline;
    GPUSampler                      m_sprite_sampler;
};

