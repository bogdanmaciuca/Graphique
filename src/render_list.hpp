#pragma once
#include "core/bit_set.hpp"
#include "core/helpers/gpu.hpp"

enum RenderCommandFlag {
    RCF_MESH,
    RCF_VERTICES,
    RCF_NORMALS,
    RCF_WIREFRAME, // TODO: Look into  gl_PrimitiveID for handling indexed models
};
using RenderCommandFlags = BitSet<RenderCommandFlag>;

struct RenderCommand {
    mat4                       transform    = mat4(1.0f);
    std::optional<GPUBuffer&>  vertex_buffer;
    std::optional<GPUBuffer&>  index_buffer;
    std::optional<GPUTexture&> texture;
    u32                        vertices_num = 0;
    u32                        indices_num  = 0;
    RenderCommandFlags         flags;
};

struct RenderList {
    void Append(const RenderCommand& command) {
        m_commands.push_back(command);
    }
    void Append(std::span<const RenderCommand> commands) {
        m_commands.insert(m_commands.end(), commands.begin(), commands.end());
    }
    void Append(const RenderList& other) {
        m_commands.insert(m_commands.end(), other.m_commands.begin(), other.m_commands.end());
    }
    void Clear() {
        m_commands.clear();
    }

    auto begin() { return m_commands.begin(); }
    auto end() { return m_commands.end(); }
private:
    std::vector<RenderCommand> m_commands;
};

