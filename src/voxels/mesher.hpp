#pragma once
#include "brick.hpp"

struct Mesher {
    struct Vertex {
        vec3 pos;
    };

    Mesher();

    void Mesh(const Brick& brick);

    const auto& GetVertices() { return m_vertices; }
    const auto& GetIndices() { return m_indices; }
private:
    std::vector<Vertex> m_vertices;
    std::vector<u32>    m_indices;
    // std::array<u32> m_cell_vertices{};
};
