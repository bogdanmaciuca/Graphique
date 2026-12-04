#pragma once

#include "camera.hpp"
#include "core/helpers.hpp"
#include "voxels/mesher.hpp"

struct Renderer {
    Renderer(SDL_GPUTextureFormat render_target_format);

    void ProcessCameraInput(std::function<void(Camera& camera)> process_camera);
    void ModifyFOV(float delta);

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

    struct GridVSUniform {
        mat4 view_proj;
        vec3 cam_pos;
    };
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
    u32                   m_voxel_index_count = 0;
};

