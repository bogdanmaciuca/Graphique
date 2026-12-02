#pragma once

#include "camera.hpp"
#include "helpers.hpp"

struct Renderer {
    Renderer();

    void RenderFrame(SDL_GPUTexture* texture, u32 width, u32 height);
private:
    Camera m_camera;
    GPUTextureEx m_depth_texture;
};

