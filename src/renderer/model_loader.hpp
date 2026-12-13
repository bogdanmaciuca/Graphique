#pragma once
#include "core/helpers/gpu.hpp"
#include "model.hpp"

struct ModelLoader {
    static constexpr size_t DEFAULT_TRANSFER_BUFFER_SIZE = 4 * 1024 * 1024; // 4MB

    ModelLoader();

    // `desired_vertex_attributes` can be used to only extract certain
    // attributes from the model and exclude others or to include attributes
    // not present in the model as empty space to be filled in later by the
    // application. Model::vertex_attributes will be the true attributes
    // present in the created GPU buffers.
    // The order of the attributes is the same as the one in `VertexAttribute`,
    // which is:
    // - Position
    // - Normal
    // - Tangent
    // - Bitangent
    // - UV
    std::optional<Model> Load(
        SDL_GPUCommandBuffer* command_buffer,
        const std::string& path,
        VertexAttributes desired_vertex_attributes,
        bool hard_requirement = true
    );
private:
    GPUTransferBufferEx m_transfer_buffer;
};

