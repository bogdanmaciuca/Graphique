#include "model_loader.hpp"

#include "log.hpp"

ModelLoader::ModelLoader(SDL_GPUDevice* device) :
    m_device(device)
{
    m_transfer_buffer = GPUTransferBufferEx::Create(device, {
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = DEFAULT_TRANSFER_BUFFER_SIZE
    }).value();
}

std::optional<Model> ModelLoader::Load(SDL_GPUCommandBuffer* command_buffer, const std::string& path) {
    Assimp::Importer importer;

    u32 flags =
        aiProcess_CalcTangentSpace       |
        aiProcess_Triangulate            |
        aiProcess_JoinIdenticalVertices  |
        aiProcess_SortByPType            |
        aiProcess_PreTransformVertices;

    const aiScene* scene = importer.ReadFile(path.c_str(), flags);
    if (!scene) {
        LogError("Could not load model '{}'", path);
        return std::nullopt;
    }

    std::vector<Vertex> vertices;
    std::vector<u32>    indices;

    for (int i = 0; i < scene->mNumMeshes; i++) {
        aiMesh* mesh = scene->mMeshes[i];
        assert(mesh->HasNormals());
        // assert(mesh->mNumUVComponents[0] == 2);

        for (int j = 0; j < mesh->mNumFaces; j++) {
            const aiFace& face = mesh->mFaces[j];
            for (int k = 0; k < 3; k++) {
                aiVector3D pos    = mesh->mVertices[face.mIndices[k]];
                aiVector3D normal = mesh->mNormals[face.mIndices[k]];
                // aiVector3D uv     = mesh->mTextureCoords[0][face.mIndices[k]];
                vertices.push_back({
                    .pos    = vec3(pos.x, pos.y, pos.z),
                    .normal = vec3(normal.x, normal.y, normal.z),
                    // .uv     = vec2(uv.x, uv.y)
                });

                indices.push_back((u32)vertices.size() - 1);
            }
        }
    }

    Model model;
    auto vertex_buffer_opt = CreateGPUBuffer(m_device, {
        .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
        .size  = (u32)vertices.size() * (u32)sizeof(Vertex)
    });
    if (!vertex_buffer_opt) {
        LogError("Could not create vertex buffer for model '{}'", path);
        return std::nullopt;
    }
    model.vertex_buffer = std::move(vertex_buffer_opt.value());

    auto index_buffer_opt = CreateGPUBuffer(m_device, {
        .usage = SDL_GPU_BUFFERUSAGE_INDEX,
        .size  = (u32)indices.size() * (u32)sizeof(u32)
    });
    if (!index_buffer_opt) {
        LogError("Could not create index buffer for model '{}'", path);
        return std::nullopt;
    }
    model.index_buffer = std::move(index_buffer_opt.value());

    m_transfer_buffer.CopyAndUpload(
        command_buffer,
        {
            GPUTransferBufferEx::Data{
                .src_ptr  = vertices.data(),
                .src_size = vertices.size() * sizeof(Vertex),
                .buffer   = model.vertex_buffer.get()
            },
            GPUTransferBufferEx::Data{
                .src_ptr  = indices.data(),
                .src_size = indices.size() * sizeof(u32),
                .buffer   = model.index_buffer.get()
            },
        }
    );

    model.vertex_count = (u32)vertices.size();
    model.index_count  = (u32)indices.size();

    return model;
}

