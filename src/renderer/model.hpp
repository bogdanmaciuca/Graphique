#pragma once
#include "core/helpers/gpu.hpp"
#include "core/bit_set.hpp"

enum VertexAttribute {
    VA_POS,
    VA_NORMAL,
    VA_TANGENT,
    VA_BITANGENT,
    VA_UV,
};
using VertexAttributes = BitSet<VertexAttribute>;

struct Model {
    GPUBuffer               vertex_buffer;
    GPUBuffer               index_buffer;
    VertexAttributes        vertex_attributes;
    u32                     vertex_count = 0;
    u32                     index_count  = 0;
    std::vector<GPUTexture> textures;
};

