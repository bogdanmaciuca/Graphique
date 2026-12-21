#pragma once
#include "core/helpers/gpu.hpp"
#include "render_list.hpp"

// Vertex attributes: position, normal, uv
struct Vertex {
    vec3 pos;
    vec3 normal;
    vec2 uv;
};

struct Model {
    GPUBuffer  vertex_buffer;
    GPUBuffer  index_buffer;
    GPUTexture texture;
    u32        indices_num  = 0;
    u32        vertices_num = 0;

    static std::optional<Model> Create(const std::string& path, GPUTransferBufferEx& transfer_buffer);
    static std::optional<Model> Create(u32 vertex_buffer_size, u32 index_buffer_size);

    RenderCommand MakeRenderCommand(const mat4& transform, RenderCommandFlags flags = { RCF_MESH });
};

