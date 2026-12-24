#pragma once
#include "core/helpers/gpu.hpp"
#include "render_list.hpp"

struct Vertex {
    vec3 pos;
    vec3 normal;
    vec3 tangent;
    vec2 uv;
};

struct Mesh {
    GPUBuffer                 vertex_buffer;
    GPUBuffer                 index_buffer;
    std::optional<GPUTexture> albedo;
    std::optional<GPUTexture> normals;
    std::optional<GPUTexture> metallic_roughness; // R = occlusion, G = roughness, B = metalness
    color4                    base_color_factor = color4(1.0f);
    f32                       metallic_factor   = 1.0f;
    f32                       roughness_factor  = 1.0f;
    color4                    emissive          = color4(1.0f);
    u32                       indices_num  = 0;
    u32                       vertices_num = 0;

    static std::optional<Mesh> Create(const std::string& path, const aiScene* scene, int mesh_idx, GPUTransferBufferEx& transfer_buffer);
};

struct Model {
    std::vector<Mesh> meshes;

    static std::optional<Model> Create(const std::string& path, GPUTransferBufferEx& transfer_buffer);
    static std::optional<Model> Create(u32 vertex_buffer_size, u32 index_buffer_size);

    RenderList MakeRenderList(const mat4& transform, RenderCommandFlags flags = { RCF_MESH });
};

