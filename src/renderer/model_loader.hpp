#pragma once
#include "core/helpers/gpu.hpp"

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

    ModelLoader();
    std::optional<Model> Load(SDL_GPUCommandBuffer* command_buffer, const std::string& path);
private:
    GPUTransferBufferEx m_transfer_buffer;
};

