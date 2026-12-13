#include "model_loader.hpp"

#include "core/log.hpp"

ModelLoader::ModelLoader() {
    m_transfer_buffer = GPUTransferBufferEx::Create({
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size  = DEFAULT_TRANSFER_BUFFER_SIZE
    }).value();
}

std::optional<Model> ModelLoader::Load(
    SDL_GPUCommandBuffer* command_buffer,
    const std::string& path,
    VertexAttributes desired_vertex_attributes,
    bool hard_requirement
) {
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

    // Check if the hard requirements are met
    if (hard_requirement) {
        if (desired_vertex_attributes.Contains(VA_POS) && !mesh->HasPositions()) {
            LogError("'{}': Positions required but not found", path);
        }
        if (desired_vertex_attributes.Contains(VA_NORMAL) && !mesh->HasNormals()) {
            LogError("'{}': Normals required but not found", path);
        }
        if (desired_vertex_attributes.Contains(VA_TANGENT) && !mesh->HasTangentsAndBitangents()) {
            LogError("'{}': Tangents required but not found", path);
        }
        if (desired_vertex_attributes.Contains(VA_BITANGENT) && !mesh->HasTangentsAndBitangents()) {
            LogError("'{}': Bitangents required but not found", path);
        }
        if (desired_vertex_attributes.Contains(VA_UV) && !mesh->HasTextureCoords(0)) {
            LogError("'{}': UVs required but not found", path);
        }
    }

    // `offsets` holds the offsets to each attribute in an imaginary `Vertex`
    // struct. It can be indexed into via the `VertexAttribute` enumerators
    std::array<u32, 5> offsets = {};
    // `vertex_size` is `sizeof(Vertex)` of the imaginary `Vertex` struct
    u32 vertex_size = 0;

    // Initialize `offsets` and `vertex_size`. All attributes except UV are vec3.
    for (int i = 0; i < offsets.size(); i++) {
        offsets[i] = vertex_size;
        if (desired_vertex_attributes.Contains((VertexAttribute)i)) {
            vertex_size += (VertexAttribute)i == VA_UV ? sizeof(vec2) : sizeof(vec3);
        }
    }

    std::vector<byte> vertices(vertex_size * mesh->mNumVertices);
    std::vector<u32>  indices;
    indices.reserve(sizeof(u32) * mesh->mNumFaces * 3);
    for (int i = 0; i < mesh->mNumVertices; i++) {
        byte* vertex_ptr = vertices.data() + i * vertex_size;
        for (auto attribute : desired_vertex_attributes) {
            byte* ptr = vertex_ptr + offsets[attribute];
            switch (attribute) {
                case VA_POS:
                    *(vec3*)ptr = vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
                    break;
                case VA_NORMAL:
                    *(vec3*)ptr = vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
                    break;
                case VA_TANGENT:
                    *(vec3*)ptr = vec3(mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z);
                    break;
                case VA_BITANGENT:
                    *(vec3*)ptr = vec3(mesh->mBitangents[i].x, mesh->mBitangents[i].y, mesh->mBitangents[i].z);
                    break;
                case VA_UV:
                    *(vec2*)ptr = vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
                    break;
            }
        }
    }

    // Fill indices buffer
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
        .size  = static_cast<u32>(vertices.size())
    });
    if (!vertex_buffer_opt) {
        LogError("Could not create vertex buffer for model '{}'", path);
        return std::nullopt;
    }
    model.vertex_buffer = std::move(vertex_buffer_opt.value());

    // Index buffer
    auto index_buffer_opt = CreateGPUBuffer({
        .usage = SDL_GPU_BUFFERUSAGE_INDEX,
        .size  = (u32)indices.size() * (u32)sizeof(u32)
    });
    if (!index_buffer_opt) {
        LogError("Could not create index buffer for model '{}'", path);
        return std::nullopt;
    }
    model.index_buffer = std::move(index_buffer_opt.value());


    // Textures and their uploads. Decoded image data is kept alive until after
    // `CopyAndUpload` has staged it into the transfer buffer.
    std::vector<std::vector<byte>> decoded_textures;
    decoded_textures.reserve(scene->mNumTextures);

    std::vector<GPUTransferBufferEx::CopyOp> copies = {
        GPUTransferBufferEx::ToBuffer(vertices.data(), vertices.size(), model.vertex_buffer),
        GPUTransferBufferEx::ToBuffer(indices.data(), indices.size() * sizeof(u32), model.index_buffer),
    };

    stbi_set_flip_vertically_on_load(true);
    for (int i = 0; i < scene->mNumTextures; i++) {
        aiTexture* ai_texture = scene->mTextures[i];

        const void*       texture_data   = ai_texture->pcData;
        u32               texture_width  = ai_texture->mWidth;
        u32               texture_height = ai_texture->mHeight;
        u32               texture_size   = texture_width * texture_height * sizeof(aiTexel);
        SDL_GPUTextureFormat format      = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;

        if (ai_texture->mHeight == 0) {
            int decoded_width, decoded_height, channels;
            stbi_uc* decoded = stbi_load_from_memory(
                reinterpret_cast<const stbi_uc*>(ai_texture->pcData),
                static_cast<int>(ai_texture->mWidth),
                &decoded_width, &decoded_height, &channels, 4
            );
            if (!decoded) {
                LogError("Could not decode embedded texture {}: {}", i, stbi_failure_reason());
                return std::nullopt;
            }

            decoded_textures.emplace_back(decoded, decoded + decoded_width * decoded_height * 4);
            stbi_image_free(decoded);

            texture_data   = decoded_textures.back().data();
            texture_width  = decoded_width;
            texture_height = decoded_height;
            texture_size   = texture_width * texture_height * 4;
            format         = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        }

        auto texture_opt = CreateGPUTexture({
            .type                 = SDL_GPU_TEXTURETYPE_2D,
            .format               = format,
            .usage                = SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width                = texture_width,
            .height               = texture_height,
        });
        if (!texture_opt) {
            LogError("Could not create GPU texture from embedded texture data");
            return std::nullopt;
        }
        model.textures.push_back(std::move(texture_opt.value()));

        copies.push_back(GPUTransferBufferEx::ToTexture(
            texture_data,
            texture_size,
            model.textures.back(),
            {
                .w = texture_width,
                .h = texture_height,
                .d = 1,
            },
            0, 0, sizeof(aiTexel)
        ));
    }

    if (!m_transfer_buffer.CopyAndUpload(command_buffer, copies)) {
        LogError("Could not upload model '{}' data to the GPU", path);
        return std::nullopt;
    }

    model.vertex_count = mesh->mNumVertices;
    model.index_count  = (u32)indices.size();

    return model;
}

