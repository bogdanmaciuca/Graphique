#pragma once

extern SDL_GPUDevice* g_device;
extern SDL_Window*    g_window;

struct ResourceDeleter {
    void operator()(SDL_GPUBuffer* ptr) const {
        SDL_ReleaseGPUBuffer(g_device, ptr);
    }
    void operator()(SDL_GPUComputePipeline* ptr) const {
        SDL_ReleaseGPUComputePipeline(g_device, ptr);
    }
    void operator()(SDL_GPUFence* ptr) const {
        SDL_ReleaseGPUFence(g_device, ptr);
    }
    void operator()(SDL_GPUGraphicsPipeline* ptr) const {
        SDL_ReleaseGPUGraphicsPipeline(g_device, ptr);
    }
    void operator()(SDL_GPUShader* ptr) const {
        SDL_ReleaseGPUShader(g_device, ptr);
    }
    void operator()(SDL_GPUTexture* ptr) const {
        SDL_ReleaseGPUTexture(g_device, ptr);
    }
    void operator()(SDL_GPUSampler* ptr) const {
        SDL_ReleaseGPUSampler(g_device, ptr);
    }
    void operator()(SDL_GPUTransferBuffer* ptr) const {
        SDL_ReleaseGPUTransferBuffer(g_device, ptr);
    }
    void operator()(SDL_Window* ptr) const {
        SDL_DestroyWindow(ptr);
    }
};

struct GPUContext {
    GPUContext(const std::string& title, int width, int height);
    ~GPUContext();
    GPUContext(const GPUContext&) = delete;
    GPUContext& operator=(const GPUContext&) = delete;
    GPUContext(GPUContext&&) = delete;
    GPUContext& operator=(GPUContext&&) = delete;
};

//
// Basic resources; thin SDL_* wrappers
//
using GPUBuffer           = std::unique_ptr<SDL_GPUBuffer, ResourceDeleter>;
using GPUComputePipeline  = std::unique_ptr<SDL_GPUComputePipeline, ResourceDeleter>;
using GPUFence            = std::unique_ptr<SDL_GPUFence, ResourceDeleter>;
using GPUGraphicsPipeline = std::unique_ptr<SDL_GPUGraphicsPipeline, ResourceDeleter>;
using GPUShader           = std::unique_ptr<SDL_GPUShader, ResourceDeleter>;
using GPUTexture          = std::unique_ptr<SDL_GPUTexture, ResourceDeleter>;
using GPUTransferBuffer   = std::unique_ptr<SDL_GPUTransferBuffer, ResourceDeleter>;
using GPUSampler          = std::unique_ptr<SDL_GPUSampler, ResourceDeleter>;
using Window              = std::unique_ptr<SDL_Window, ResourceDeleter>;

//
// Shader utilities; mainly used internally
//
struct ReflectionData {
    u32 num_samplers                   = 0;
    u32 num_readonly_storage_textures  = 0;
    u32 num_readonly_storage_buffers   = 0;
    u32 num_readwrite_storage_textures = 0;
    u32 num_readwrite_storage_buffers  = 0;
    u32 num_uniform_buffers            = 0;
    u32 threadcount_x                  = 0;
    u32 threadcount_y                  = 0;
    u32 threadcount_z                  = 0;
    std::vector<SDL_GPUVertexAttribute> vertex_attributes;
    std::unordered_map<std::string, u32> uniform_bindings;
};

using ShaderDefine       = std::pair<std::string, std::string>;
using ShaderDefineVector = std::vector<ShaderDefine>;

std::optional<std::vector<u32>> CompileShader(const std::string& path, EShLanguage stage, const ShaderDefineVector& defines);
std::optional<ReflectionData> ReflectShader(std::span<u32> spirv_code);

//
// Create* functions for the basic resources we wrapped
//
std::optional<GPUBuffer> CreateGPUBuffer(const SDL_GPUBufferCreateInfo& create_info);
std::optional<GPUComputePipeline> CreateGPUComputePipeline(const SDL_GPUComputePipelineCreateInfo& create_info);
std::optional<GPUComputePipeline> CreateGPUComputePipeline(const std::string& path, ShaderDefineVector defines = {}, ReflectionData* reflection = nullptr);
std::optional<GPUGraphicsPipeline> CreateGPUGraphicsPipeline(const SDL_GPUGraphicsPipelineCreateInfo& create_info);
std::optional<GPUSampler> CreateGPUSampler(const SDL_GPUSamplerCreateInfo& create_info);
std::optional<GPUShader> CreateGPUShader(const SDL_GPUShaderCreateInfo& create_info, const ShaderDefineVector& defines = {});
std::optional<GPUShader> CreateGPUShader(const std::string& path, const ShaderDefineVector& defines = {}, ReflectionData* reflection = nullptr);
std::optional<GPUShader> CreateGPUShaderFragment(const std::string& path, ReflectionData* reflection = nullptr);
std::optional<GPUShader> CreateGPUShaderVertex(const std::string& path, ReflectionData* reflection = nullptr);
std::optional<GPUTexture> CreateGPUTexture(const SDL_GPUTextureCreateInfo& create_info);
std::optional<GPUTransferBuffer> CreateGPUTransferBuffer(const SDL_GPUTransferBufferCreateInfo& create_info);
std::optional<Window> CreateWindow(const std::string& title, int w, int h);

//
// Other helper functions
//
GPUFence SubmitGPUCommandBufferWithFence(SDL_GPUCommandBuffer* command_buffer);
void SubmitGPUCommandBufferAndWait(SDL_GPUCommandBuffer* command_buffer);
SDL_GPURenderPass* BeginGPURenderPass(
    SDL_GPUCommandBuffer* command_buffer,
    SDL_GPUTexture* texture,
    bool clear = true,
    SDL_GPUTexture* depth_texture = nullptr
);

enum BlendStateConfig {
    BSC_NONE,
    BSC_ORDERED_TRANSPARENCY
};
SDL_GPUColorTargetBlendState GenerateBlendState(BlendStateConfig config);

template<typename T>
struct GPUResourceEx {
    bool IsValid() const { return (bool)m_res; }
    [[nodiscard]] auto Get() const { return m_res.get(); }

protected:
    void Set(T&& resource) { m_res = std::move(resource); }

    T m_res;
};

//
// Extented resources; these encapsulate a basic resource + some metadata and
// functionality
//
struct GPUComputePipelineEx : GPUResourceEx<GPUComputePipeline> {
    static std::optional<GPUComputePipelineEx> Create(
        const std::string& path,
        const ShaderDefineVector& defines
    );

    bool ReloadIfModified();
    void SetBindings(
        std::span<const SDL_GPUStorageTextureReadWriteBinding> textures,
        std::span<const SDL_GPUStorageBufferReadWriteBinding> buffers);
    bool SetDefines(ShaderDefineVector defines, bool rebuild = true);
    void DispatchAsPass(SDL_GPUCommandBuffer* command_buffer, u32 work_x, u32 work_y, u32 work_z) const;

    void PushUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const void* ptr, size_t size) const;
    template<typename T>
    void PushUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const T& value) const {
        PushUniform(command_buffer, name, &value, sizeof(T));
    }
private:
    bool RebuildPipeline();

    std::unordered_map<std::string, u32> uniform_bindings;

    std::string                     m_path;
    std::filesystem::file_time_type m_last_write_time;

    std::vector<SDL_GPUStorageTextureReadWriteBinding> m_texture_bindings;
    std::vector<SDL_GPUStorageBufferReadWriteBinding>  m_buffer_bindings;

    ShaderDefineVector m_defines;

    u32 m_thread_count_x = 1;
    u32 m_thread_count_y = 1;
    u32 m_thread_count_z = 1;
};

struct GPUGraphicsPipelineEx : GPUResourceEx<GPUGraphicsPipeline> {
    // The `vertex_shader`, `fragment_shader` and `vertex_input_state` fields
    // of `SDL_GPUGraphicsPipelineCreateInfo` are automatically filled via
    // shader compilation/reflection.
    static std::optional<GPUGraphicsPipelineEx> Create(
        const std::string& path,
        const SDL_GPUGraphicsPipelineCreateInfo& create_info
    );

    bool ReloadIfModified();

    void PushVSUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const void* ptr, size_t size) const;
    template<typename T>
    void PushVSUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const T& value) const {
        PushVSUniform(command_buffer, name, &value, sizeof(T));
    }

    void PushFSUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const void* ptr, size_t size) const;
    template<typename T>
    void PushFSUniform(SDL_GPUCommandBuffer* command_buffer, const std::string& name, const T& value) const {
        PushFSUniform(command_buffer, name, &value, sizeof(T));
    }
private:
    bool RebuildPipeline();

    std::unordered_map<std::string, u32> uniform_bindings_vs;
    std::unordered_map<std::string, u32> uniform_bindings_fs;

    std::string m_path;
    SDL_GPUGraphicsPipelineCreateInfo m_create_info;
    std::filesystem::file_time_type m_last_write_time;
    std::vector<SDL_GPUColorTargetDescription>  m_color_targets;
    std::vector<SDL_GPUVertexBufferDescription> m_vertex_buffers;
};

struct GPUTextureEx : GPUResourceEx<GPUTexture> {
    static std::optional<GPUTextureEx> Create(const SDL_GPUTextureCreateInfo& create_info, bool lazy = false);

    // Resizes the texture if one of the dimensions is less than the required
    // ones. All data gets erased.
    bool EnsureSize(u32 width, u32 height, u32 depth = 1);
    // Resizes the texture if the dimensions don't match exactly. All data gets
    // erased.
    bool Resize(u32 width, u32 height, u32 depth = 1);
    auto GetCreateInfo() const { return m_create_info; }
    auto GetWidth() const { return m_create_info.width; }
    auto GetHeight() const { return m_create_info.height; }
    auto GetDepth() const { return m_create_info.layer_count_or_depth; }
    auto GetFormat() const { return m_create_info.format; }
private:
    bool Recreate(u32 width, u32 height, u32 depth);

    SDL_GPUTextureCreateInfo m_create_info;
};

struct GPUTransferBufferEx : GPUResourceEx<GPUTransferBuffer> {
    struct Data {
        void*          src_ptr  = nullptr;
        size_t         src_size = 0;
        SDL_GPUBuffer* buffer   = nullptr;
    };

    static std::optional<GPUTransferBufferEx> Create(const SDL_GPUTransferBufferCreateInfo& create_info);

    bool EnsureSize(u32 new_size);
    void Copy(void* ptr, size_t size, bool cycle = false);
    void CopyAndUpload(SDL_GPUCommandBuffer* command_buffer, std::initializer_list<Data> datas, bool cycle = false);
private:
    SDL_GPUTransferBufferCreateInfo m_create_info;
};

//
// ImGui RAII helper. Must be defined only once and passed by reference if needed.
// Eliminates some boilerplate
//
struct ImGuiHelper {
    ImGuiHelper();
    ~ImGuiHelper();
    ImGuiHelper(const ImGuiHelper&) = delete;
    ImGuiHelper& operator=(const ImGuiHelper&) = delete;
    ImGuiHelper(ImGuiHelper&&) = delete;
    ImGuiHelper& operator=(ImGuiHelper&&) = delete;

    void NewFrame();
    void EndFrame();
    void DispatchRenderPass(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height, bool clear = false);
private:
};

//
// Helper for creating vertical split screen of ImGui control panel and
// rendered scene. Also sets ImGuizmo draw list and rect
//
struct ControlPanelAndScene {
    ControlPanelAndScene(GPUTextureEx& scene_texture);
    ~ControlPanelAndScene() = default;
    ControlPanelAndScene(const ControlPanelAndScene&) = delete;
    ControlPanelAndScene& operator=(const ControlPanelAndScene&) = delete;
    ControlPanelAndScene(ControlPanelAndScene&&) = delete;
    ControlPanelAndScene& operator=(ControlPanelAndScene&&) = delete;

    void BeginControlPanel();
    void EndControlPanel();

    void BeginScene();
    void EndScene();

    auto SceneIsFocused() { return m_scene_is_focused; }
    auto GetScenePos() { return m_scene_pos; };
    auto GetSceneSize() { return m_scene_size; };
private:
    GPUTextureEx& m_scene_texture;

    ImGuiID m_dockspace_id     = 0;
    bool    m_scene_is_focused = false;
    ImVec2  m_scene_pos;
    ImVec2  m_scene_size;
};

