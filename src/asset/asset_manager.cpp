#include "asset_manager.hpp"

#include "core/log.hpp"
#include "core/io.hpp"

AssetManager::AssetManager() {
    m_transfer_buffer = GPUTransferBufferEx::Create({
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size  = DEFAULT_TRANSFER_BUFFER_SIZE
    }).value();
}

std::optional<AssetRef<GPUComputePipelineEx>> AssetManager::LoadComputePipeline(const std::string& path, const ShaderDefineVector& defines) {
    auto shader_source_opt = ReadFile(path);
    if (!shader_source_opt) {
        LogError("Could not open compute pipeline shader source file '{}'", path);
        return std::nullopt;
    }

    auto pipeline_opt = GPUComputePipelineEx::Create(*shader_source_opt, defines);
    if (!pipeline_opt) {
        LogError("Could not create compute pipeline");
        return std::nullopt;
    }

    auto asset = Asset{
        .resource   = std::move(*pipeline_opt),
        .path       = path,
        .last_write = GetLastWriteTime(path).value()
    };
    PoolHandle handle = m_assets.Add(std::move(asset));
    return AssetRef<GPUComputePipelineEx>(handle, this);
}

std::optional<AssetRef<GPUGraphicsPipelineEx>> AssetManager::LoadGraphicsPipeline(
    const std::string& path,
    const SDL_GPUGraphicsPipelineCreateInfo& create_info,
    const ShaderDefineVector& defines,
    bool vertex_input_rate_instance
) {
    auto shader_source_opt = ReadFile(path);
    if (!shader_source_opt) {
        LogError("Could not open graphics pipeline shader source file '{}'", path);
        return std::nullopt;
    }

    auto pipeline_opt = GPUGraphicsPipelineEx::Create(
        *shader_source_opt, create_info, defines, vertex_input_rate_instance);
    if (!pipeline_opt) {
        LogError("Could not create graphics pipeline");
        return std::nullopt;
    }

    auto asset = Asset{
        .resource   = std::move(*pipeline_opt),
        .path       = path,
        .last_write = GetLastWriteTime(path).value()
    };
    PoolHandle handle = m_assets.Add(std::move(asset));
    return AssetRef<GPUGraphicsPipelineEx>(handle, this);
}

std::optional<AssetRef<Model>> AssetManager::LoadModel(const std::string& path, SDL_GPUCommandBuffer* command_buffer) {
    // TODO: move this Map-Unmap somewhere else, more general
    m_transfer_buffer.Map(true);
    auto model_opt = Model::Create(path, m_transfer_buffer);
    m_transfer_buffer.UnmapAndCopy(command_buffer);

    if (!model_opt) {
        return std::nullopt;
    }

    Asset asset = {
        .resource   = std::move(*model_opt),
        .path       = path,
        .last_write = GetLastWriteTime(path).value()
    };
    PoolHandle handle = m_assets.Add(std::move(asset));
    return AssetRef<Model>(handle, this);
}

std::optional<AssetRef<Sprite>> AssetManager::LoadSprite(const std::string& path, SDL_GPUCommandBuffer* command_buffer) {
    m_transfer_buffer.Map(true);
    auto sprite_opt = Sprite::Create(path, m_transfer_buffer);
    m_transfer_buffer.UnmapAndCopy(command_buffer);

    if (!sprite_opt) {
        return std::nullopt;
    }

    Asset asset = {
        .resource   = std::move(*sprite_opt),
        .path       = path,
        .last_write = GetLastWriteTime(path).value()
    };
    PoolHandle handle = m_assets.Add(std::move(asset));
    return AssetRef<Sprite>(handle, this);
}


void AssetManager::ReloadAssetsIfModified(SDL_GPUCommandBuffer* command_buffer) {
    for (auto& asset : m_assets) {
        std::error_code ec;
        auto current = std::filesystem::last_write_time(asset.path, ec);
        if (ec) {
            continue;
        }
        if (current == asset.last_write) {
            continue;
        }

        asset.last_write = current;

        std::visit(overloaded{
            [&](GPUComputePipelineEx& pipeline) {
                auto shader_source_opt = ReadFile(asset.path);
                if (!shader_source_opt) {
                    LogError("Could not open compute pipeline shader source file '{}'", asset.path);
                    return;
                }
                if (!pipeline.Recreate(*shader_source_opt)) {
                    LogError("Could not recreate compute pipeline '{}'", asset.path);
                }
                else {
                    LogInfo("Hot-reloaded compute pipeline '{}'", asset.path);
                }
            },
            [&](GPUGraphicsPipelineEx& pipeline) {
                auto shader_source_opt = ReadFile(asset.path);
                if (!shader_source_opt) {
                    LogError("Could not open graphics pipeline shader source file '{}'", asset.path);
                    return;
                }
                if (!pipeline.Recreate(*shader_source_opt)) {
                    LogError("Could not recreate graphics pipeline '{}'", asset.path);
                }
                else {
                    LogInfo("Hot-reloaded graphics pipeline '{}'", asset.path);
                }
            },
            [&](Model& model) {
                if (!m_transfer_buffer.IsMapped()) {
                    m_transfer_buffer.Map(true);
                }

                auto model_opt = Model::Create(asset.path, m_transfer_buffer);
                if (!model_opt) {
                    LogError("Could not reload model '{}'", asset.path);
                    return;
                }
                else {
                    LogInfo("Hot-reloaded model '{}'", asset.path);
                }
                model = std::move(*model_opt);
            },
            [&](Sprite& sprite) {
                if (!m_transfer_buffer.IsMapped()) {
                    m_transfer_buffer.Map(true);
                }

                auto sprite_opt = Sprite::Create(asset.path, m_transfer_buffer);
                if (!sprite_opt) {
                    LogError("Could not reload sprite '{}'", asset.path);
                    return;
                }
                else {
                    LogInfo("Hot-reloaded sprite '{}'", asset.path);
                }
                sprite = std::move(*sprite_opt);
            }
        }, asset.resource);
    }

    // If a model/sprite has been encountered and the transfer buffer has been
    // mapped, unmap and copy the data to the GPU
    if (m_transfer_buffer.IsMapped()) {
        m_transfer_buffer.UnmapAndCopy(command_buffer, true);
    }
}

AssetManager::Asset& AssetManager::Get(PoolHandle handle) {
    return m_assets[handle];
}

