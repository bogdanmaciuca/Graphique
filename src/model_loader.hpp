#pragma once
#include "helpers.hpp"

struct Vertex {
    vec3 pos;
    vec3 normal;
    vec2 uv;
};

struct Model {
    GPUBuffer vertex_buffer;
    GPUBuffer index_buffer;
    u32 vertex_count = 0;
    u32 index_count  = 0;
    std::vector<GPUTexture> textures;
};

struct ModelLoader {
    static constexpr size_t DEFAULT_TRANSFER_BUFFER_SIZE = 4 * 1024 * 1024; // 4MB

    ModelLoader(SDL_GPUDevice* device);
    std::optional<Model> Load(SDL_GPUCommandBuffer* command_buffer, const std::string& path);
private:
    SDL_GPUDevice* m_device;

    GPUTransferBufferEx m_transfer_buffer;
};

