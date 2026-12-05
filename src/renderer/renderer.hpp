#pragma once

#include "camera.hpp"
#include "core/helpers.hpp"
#include "voxels/mesher.hpp"

struct Renderer {
    Renderer(SDL_GPUTextureFormat render_target_format);

    void ProcessCameraInput(std::function<void(Camera& camera)> process_camera);
    void ModifyFOV(float delta);

    mat4 GetViewMatrix() const;
    mat4 GetProjectionMatrix(u32 width, u32 height) const;

    bool UploadVoxelMesh(
        SDL_GPUCommandBuffer* command_buffer,
        std::span<const Mesher::Vertex> vertices,
        std::span<const u32> indices
    );

    void ImGuiSection();
    void RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height);
private:
    Camera                m_camera = Camera(vec3(0.0f, 0.0f, 3.0f));

    float                 m_fov     = 77.0f; // Degrees
    float                 m_fov_min = 20.0f; // Degrees
    float                 m_fov_max = 90.0f; // Degrees

    float                 m_near = 0.01f;
    float                 m_far  = 100.0f;

    GPUTextureEx          m_depth_texture;

    struct GridFSCamera {
        mat4 inv_view_proj;
        mat4 view_proj;
        vec3 camera_pos;
        float padding;
        vec2 resolution;
    };
    struct GridFSSettings {
        vec4  line_color       = vec4(0.8f, 0.6f, 0.4f, 1.0f);
        float line_width       = 1.0f;
        float line_fade_near   = 1.0f;
        float line_fade_far    = 20.0f;
        float padding;
        vec4  point_color      = vec4(1);
        float point_radius     = 3.0f;
        float point_fade_near  = 0.25f;
        float point_fade_far   = 4.0f;
    };
    GridFSSettings m_grid_settings;
    GPUGraphicsPipelineEx m_grid_pipeline;

    struct RaymarchFSUniform {
        mat4 inv_proj;
        mat4 inv_view;
        mat4 view_proj;
    };
    GPUGraphicsPipelineEx m_raymarch_pipeline;
    GPUBuffer             m_shapes_ssbo;

    struct VoxelVSUniform {
        mat4 view_proj;
        mat4 model;
    };
    GPUGraphicsPipelineEx m_voxel_pipeline;
    GPUBuffer             m_voxel_vertex_buffer;
    GPUBuffer             m_voxel_index_buffer;
    GPUTransferBufferEx   m_voxel_transfer_buffer;
    u32                   m_voxel_vertex_capacity = 0;
    u32                   m_voxel_index_capacity  = 0;
    u32                   m_voxel_index_count     = 0;
};

