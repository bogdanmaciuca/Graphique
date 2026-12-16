#include "renderer.hpp"

Renderer::Renderer(AssetManager& asset_manager, SDL_GPUTextureFormat render_target_format) :
    m_render_target_format(render_target_format)
{
    // Depth texture
    m_depth_texture = GPUTextureEx::Create({
        .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        .usage  = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
    }, true).value();

    // Grid pipeline
    SDL_GPUColorTargetDescription color_target = {
        .format      = m_render_target_format,
        .blend_state = GenerateBlendState(BSC_ORDERED_TRANSPARENCY),
    };
    m_grid_pipeline = asset_manager.LoadGraphicsPipeline("shaders/grid.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = false,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        }
    }).value();

    // Object pipeline
    m_object_pipeline = asset_manager.LoadGraphicsPipeline("shaders/object.glsl", {
        .rasterizer_state = {
            .cull_mode = SDL_GPU_CULLMODE_BACK,
        },
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        }
    }).value();

    m_object_normals_pipeline = asset_manager.LoadGraphicsPipeline("shaders/object_normals.glsl", {
        .depth_stencil_state = {
            .compare_op         = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test  = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &color_target,
            .num_color_targets         = 1,
            .depth_stencil_format      = m_depth_texture.GetFormat(),
            .has_depth_stencil_target  = true,
        },
    }, {}, true).value();

    // Object sampler
    m_object_sampler = CreateGPUSampler({
        .min_filter     = SDL_GPU_FILTER_LINEAR,
        .mag_filter     = SDL_GPU_FILTER_LINEAR,
        .mipmap_mode    = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR,
        .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
        .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
        .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
    }).value();
}

void Renderer::ProcessCameraInput(std::function<void(Camera& camera)> process_camera) {
    process_camera(m_camera);
}

void Renderer::ModifyFOV(float delta) {
    m_fov += delta;
}

void Renderer::PushObject(const RenderObject& object) {
    m_objects.push_back(&object);
}

void Renderer::ImGuiSection() {
    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_Framed |
        ImGuiTreeNodeFlags_SpanFullWidth;

#define SUBSECTION(title, add_flags, body)                     \
    do {                                                       \
        if (ImGui::TreeNodeEx((title), flags | (add_flags))) { \
            body                                               \
            ImGui::TreePop();                                  \
        }                                                      \
    } while (0)

    SUBSECTION("Renderer", 0, {
        GenerateImGuiFor<true>(*this);
        SUBSECTION("Grid", 0, {
            GenerateImGuiFor(m_grid_settings);
        });
        SUBSECTION("Normals", 0, {
            GenerateImGuiFor(m_normals_settings);
            GenerateImGuiFor(m_normals_color);
        });
    });
}

void Renderer::RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height) {
    m_depth_texture.Resize(width, height);

    mat4 projection = glm::perspective(glm::radians(m_fov), (float)width / height, m_near, m_far);
    mat4 view = m_camera.GetViewMatrix();

    auto render_pass = BeginGPURenderPass(command_buffer, texture, true, m_depth_texture.Get());

    // Objects
    for (auto object : m_objects) {
        // Pipeline
        SDL_BindGPUGraphicsPipeline(render_pass, m_object_pipeline->Get());

        // Uniforms
        mat4 mvp = projection * view * object->transform;
        m_object_pipeline->PushVSUniform(command_buffer, "MVP", mvp);

        // Sampler
        BindGPUFragmentSamplers(render_pass, GPUSamplerBinding{ .texture = object->model->texture, .sampler = m_object_sampler});

        // Vertex and index buffers
        BindVertexAndIndexBuffers(render_pass, object->model->vertex_buffer, object->model->index_buffer);

        SDL_DrawGPUIndexedPrimitives(render_pass, object->model->indices_num, 1, 0, 0, 0);

        // Normals
        if (m_draw_normals) {
            m_object_normals_pipeline->PushVSUniform(command_buffer, "Camera", ObjectNormalsVSCamera{
                .view_proj  = projection * view,
                .cam_pos    = m_camera.GetPosition(),
            });
            m_normals_settings.resolution = vec2(width, height);
            m_object_normals_pipeline->PushVSUniform(command_buffer, "Settings", m_normals_settings);
            m_object_normals_pipeline->PushVSUniform(command_buffer, "Model", object->transform);
            m_object_normals_pipeline->PushFSUniform(command_buffer, "Color", m_normals_color);
            SDL_BindGPUGraphicsPipeline(render_pass, m_object_normals_pipeline->Get());
            SDL_DrawGPUPrimitives(render_pass, 6, object->model->vertices_num, 0, 0);
        }
    }

    // Grid
    m_grid_pipeline->PushFSUniform(command_buffer, "Camera", GridFSCamera{
        .inv_view_proj = glm::inverse(projection * view),
        .view_proj     = projection * view,
        .camera_pos    = m_camera.GetPosition(),
        .resolution    = vec2(width, height)
    });
    m_grid_pipeline->PushFSUniform(command_buffer, "Settings", m_grid_settings);
    SDL_BindGPUGraphicsPipeline(render_pass, m_grid_pipeline->Get());
    SDL_DrawGPUPrimitives(render_pass, 6, 1, 0, 0);

    SDL_EndGPURenderPass(render_pass);

    m_objects.clear();
}

