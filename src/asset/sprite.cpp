#include "sprite.hpp"

#include "core/log.hpp"

std::optional<Sprite> Sprite::Create(const std::string& path, GPUTransferBufferEx& transfer_buffer) {
    Sprite sprite;

    stbi_set_flip_vertically_on_load(true);
    int channels;
    int width, height;
    u8* pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);

    auto texture_opt = CreateGPUTexture({
        .type   = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width  = static_cast<u32>(width),
        .height = static_cast<u32>(height),
    });
    if (!texture_opt) {
        LogError("Could not create texture for sprite '{}'", path);
        return std::nullopt;
    }

    sprite.texture = std::move(*texture_opt);
    if (!transfer_buffer.StageTexture(sprite.texture, pixels, width * height * 4, width, height)) {
        LogError("Could not stage texture for sprite '{}'", path);
        return std::nullopt;
    }

    return sprite;
}

