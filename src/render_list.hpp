#pragma once
#include "core/bit_set.hpp"
#include "core/helpers/gpu.hpp"

enum RenderCommandFlag {
    RCF_MESH,
    RCF_VERTICES,
    RCF_NORMALS,
    RCF_WIREFRAME, // TODO: Wireframe manager
    RCF_SPRITE,
};
using RenderCommandFlags = BitSet<RenderCommandFlag>;

// TODO: switch to raw pointers instead of std::optional<T&>
struct RenderCommand {
    mat4                       transform    = mat4(1.0f);

    // Meshes
    std::optional<GPUBuffer&>  vertex_buffer;
    std::optional<GPUBuffer&>  index_buffer;
    std::optional<GPUTexture&> texture;
    u32                        vertices_num = 0;
    u32                        indices_num  = 0;
    RenderCommandFlags         flags;

    // Sprites
    vec2 size; // In pixels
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

    template<typename F>
    void View(RenderCommandFlags flags, F&& f) {
        for (const auto& command : m_commands) {
            if (command.flags.Contains(flags)) {
                f(command);
            }
        }
    }

    auto begin() { return m_commands.begin(); }
    auto end() { return m_commands.end(); }
private:
    std::vector<RenderCommand> m_commands;
};

