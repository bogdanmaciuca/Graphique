#pragma once
#include "core/helpers/gpu.hpp"

struct Sprite {
    GPUTexture texture;

    static std::optional<Sprite> Create(const std::string& path, GPUTransferBufferEx& transfer_buffer);
};

