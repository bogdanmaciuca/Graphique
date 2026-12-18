#pragma once
#include "core/helpers/gpu.hpp"

// Vertex attributes: position, normal, uv
struct Vertex {
    vec3 pos;
    vec3 normal;
    vec2 uv;
};

struct Model {
    GPUBuffer  vertex_buffer;
    GPUBuffer  index_buffer;
    u32        indices_num  = 0;
    u32        vertices_num = 0;
    GPUTexture texture;

    static std::optional<Model> Create(const std::string& path, GPUTransferBufferEx& transfer_buffer);
    static std::optional<Model> Create(u32 vertex_buffer_size, u32 index_buffer_size);
};

