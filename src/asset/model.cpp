#include "model.hpp"

#include "core/log.hpp"

std::optional<Model> Model::Create(const std::string& path, GPUTransferBufferEx& transfer_buffer) {
    assert(transfer_buffer.IsMapped());

    Assimp::Importer importer;
    u32 flags = aiProcess_PreTransformVertices;

    const aiScene* scene = importer.ReadFile(path.c_str(), flags);
    if (!scene) {
        LogError("Could not load model '{}'", path);
        return std::nullopt;
    }

    assert(scene->mNumMeshes == 1 && "Only 1 mesh per model is supported");
    aiMesh* mesh = scene->mMeshes[0];

    assert(mesh->GetNumUVChannels() <= 1 && "At most 1 UV channel is supported");
    assert(mesh->HasFaces());

    if (!mesh->HasPositions()) {
        LogError("'{}': Positions required but not found", path);
        return std::nullopt;
    }
    if (!mesh->HasNormals()) {
        LogError("'{}': Normals required but not found", path);
        return std::nullopt;
    }
    if (!mesh->HasTextureCoords(0)) {
        LogError("'{}': UVs required but not found", path);
        return std::nullopt;
    }

    std::vector<Vertex> vertices(mesh->mNumVertices);
    for (int i = 0; i < mesh->mNumVertices; i++) {
        vertices[i] = Vertex{
            .pos    = vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z),
            .normal = vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z),
            .uv     = vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y),
        };
    }

    std::vector<u32> indices;
    indices.reserve(mesh->mNumFaces * 3);
    for (int i = 0; i < mesh->mNumFaces; i++) {
        const aiFace& face = mesh->mFaces[i];
        assert(face.mNumIndices == 3 && "Models must be triangulated!");
        for (int j = 0; j < 3; j++) {
            indices.push_back(face.mIndices[j]);
        }
    }

    Model model;

    // Vertex buffer
    auto vertex_buffer_opt = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size  = static_cast<u32>(vertices.size() * sizeof(Vertex))
    });
    if (!vertex_buffer_opt) {
        LogError("Could not create vertex buffer for model '{}'", path);
        return std::nullopt;
    }
    model.vertex_buffer = std::move(vertex_buffer_opt.value());
    model.vertices_num = static_cast<u32>(vertices.size());
    transfer_buffer.StageBuffer(model.vertex_buffer, vertices);

    // Index buffer
    auto index_buffer_opt = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_INDEX | (GPH_DEBUG ? SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ : 0),
        .size  = static_cast<u32>(indices.size() * sizeof(u32))
    });
    if (!index_buffer_opt) {
        LogError("Could not create index buffer for model '{}'", path);
        return std::nullopt;
    }
    model.index_buffer = std::move(index_buffer_opt.value());
    model.indices_num  = static_cast<u32>(indices.size());
    transfer_buffer.StageBuffer(model.index_buffer, indices);

    // Texture
    std::vector<byte> decoded_texture;
    const void*       texture_data   = nullptr;
    u32               texture_width  = 0;
    u32               texture_height = 0;
    u32               texture_size   = 0;

    if (scene->mNumTextures > 0) {
        aiTexture* ai_texture = scene->mTextures[0];

        texture_data   = ai_texture->pcData;
        texture_width  = ai_texture->mWidth;
        texture_height = ai_texture->mHeight;
        texture_size   = texture_width * texture_height * sizeof(aiTexel);
        SDL_GPUTextureFormat format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;

        if (ai_texture->mHeight == 0) {
            stbi_set_flip_vertically_on_load(true);
            int decoded_width, decoded_height, channels;
            stbi_uc* decoded = stbi_load_from_memory(
                reinterpret_cast<const stbi_uc*>(ai_texture->pcData),
                static_cast<int>(ai_texture->mWidth),
                &decoded_width, &decoded_height, &channels, 4
            );
            if (!decoded) {
                LogError("Could not decode embedded texture: {}", stbi_failure_reason());
                return std::nullopt;
            }

            decoded_texture.assign(decoded, decoded + decoded_width * decoded_height * 4);
            stbi_image_free(decoded);

            texture_data   = decoded_texture.data();
            texture_width  = decoded_width;
            texture_height = decoded_height;
            texture_size   = texture_width * texture_height * 4;
            format         = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        }

        auto texture_opt = CreateGPUTexture({
            .type   = SDL_GPU_TEXTURETYPE_2D,
            .format = format,
            .usage  = SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width  = texture_width,
            .height = texture_height,
        });
        if (!texture_opt) {
            LogError("Could not create GPU texture from embedded texture data");
            return std::nullopt;
        }
        model.texture = std::move(texture_opt.value());
        transfer_buffer.StageTexture(model.texture, texture_data, texture_size, texture_width, texture_height);
    }

    return model;
}

std::optional<Model> Model::Create(u32 vertex_buffer_size, u32 index_buffer_size) {
    Model model;

    auto vertex_buffer_opt = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size  = vertex_buffer_size
    });
    if (!vertex_buffer_opt) {
        LogError("Could not create GPU vertex buffer for model");
        return std::nullopt;
    }
    model.vertex_buffer = std::move(*vertex_buffer_opt);

    auto index_buffer_opt = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_INDEX,
        .size  = index_buffer_size
    });
    if (!index_buffer_opt) {
        LogError("Could not create GPU index buffer for model");
        return std::nullopt;
    }
    model.index_buffer = std::move(*index_buffer_opt);

    return model;
}

RenderCommand Model::MakeRenderCommand(const mat4& transform, RenderCommandFlags flags) {
    return RenderCommand{
        .transform     = transform,
        .vertex_buffer = &vertex_buffer,
        .index_buffer  = &index_buffer,
        .texture       = &texture,
        .vertices_num  = vertices_num,
        .indices_num   = indices_num,
        .flags         = flags,
    };
}
