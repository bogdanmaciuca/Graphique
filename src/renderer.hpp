#pragma once

#include "camera.hpp"
#include "helpers.hpp"

struct Renderer {
    Renderer(SDL_GPUTextureFormat render_target_format);

    void ProcessCameraInput(std::function<void(Camera& camera)> process_camera);
    void RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height);
private:
    Camera                m_camera;
    GPUTextureEx          m_depth_texture;

    GPUGraphicsPipelineEx m_grid_pipeline;
};

