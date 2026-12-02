#include "renderer.hpp"

Renderer::Renderer() {
    // m_depth_texture = GPUTextureEx::Create({
    //     .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
    //     .usage  = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
    // }, false).value();
}

void Renderer::RenderFrame(SDL_GPUTexture* texture, u32 width, u32 height) {
    // m_depth_texture.Resize(width, height);
}

