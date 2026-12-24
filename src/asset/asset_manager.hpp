#pragma once
#include "core/helpers/gpu.hpp"
#include "core/pool.hpp"
#include "model.hpp"
#include "sprite.hpp"

struct AssetManager;

template<typename T>
struct AssetRef {
    AssetRef() = default;
    AssetRef(PoolHandle handle, AssetManager* manager) :
        m_handle(handle), m_manager(manager) {}

    T* operator->() { return &Get(); }
    const T* operator->() const { return &Get(); }

    T& operator*() { return Get(); }
    const T& operator*() const { return Get(); }

    T& Get();
    const T& Get() const;

    PoolHandle GetPoolHandle() const { return m_handle; }
    const AssetManager& GetAssetManager() const { return *m_manager; }
private:
    PoolHandle    m_handle  = {};
    AssetManager* m_manager = nullptr;
};

// TODO: batch LoadModel and LoadSprite calls into a single transfer buffer and copy pass
struct AssetManager {
    static constexpr u32 DEFAULT_TRANSFER_BUFFER_SIZE = 128 * 1024 * 1024;

    AssetManager();

    std::optional<AssetRef<GPUComputePipelineEx>> LoadComputePipeline(
        const std::string& path,
        const ShaderDefineVector& defines = {});

    std::optional<AssetRef<GPUGraphicsPipelineEx>> LoadGraphicsPipeline(
        const std::string& path,
        const SDL_GPUGraphicsPipelineCreateInfo& create_info,
        const ShaderDefineVector& defines = {},
        bool vertex_input_rate_instance = false);

    std::optional<AssetRef<Model>> LoadModel(const std::string& path, SDL_GPUCommandBuffer* command_buffer);

    std::optional<AssetRef<Sprite>> LoadSprite(const std::string& path, SDL_GPUCommandBuffer* command_buffer);

    void ReloadAssetsIfModified(SDL_GPUCommandBuffer* command_buffer);
private:
    using Resource = std::variant<
        GPUComputePipelineEx,
        GPUGraphicsPipelineEx,
        Model,
        Sprite
    >;

    struct Asset {
        Resource                        resource;
        std::string                     path;
        std::filesystem::file_time_type last_write;
    };
    Pool<Asset> m_assets;
    Asset& Get(PoolHandle handle);

    template<typename T>
    friend struct AssetRef;

    GPUTransferBufferEx m_transfer_buffer;
};

template<typename T>
T& AssetRef<T>::Get() {
    return std::get<T>(m_manager->Get(m_handle).resource);
}

template<typename T>
const T& AssetRef<T>::Get() const {
    return std::get<T>(m_manager->Get(m_handle).resource);
}
