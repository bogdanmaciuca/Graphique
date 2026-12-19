#include "renderer.hpp"
#include "core/log.hpp"

Renderer::Renderer(AssetManager& asset_manager, SDL_GPUTextureFormat render_target_format) :
    m_render_target_format(render_target_format)
{
    // Depth texture
    m_depth_texture = GPUTextureEx::Create({
        .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        .usage  = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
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

    m_normals.pipeline = asset_manager.LoadGraphicsPipeline("shaders/object_normals.glsl", {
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
        },
    }, {}, true).value();

    m_points.pipeline = asset_manager.LoadGraphicsPipeline("shaders/object_points.glsl", {
        .rasterizer_state = {
            .depth_bias_constant_factor = -10.0f,
            .enable_depth_bias          = true
        },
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
        },
    }, {}, true).value();

    // Object sampler
    m_object_sampler = CreateGPUSampler({}).value();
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

void Renderer::RenderFrame(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height) {
    m_depth_texture.Resize(width, height);

    mat4 projection = glm::perspective(glm::radians(m_fov), (float)width / height, m_near, m_far);
    mat4 view = m_camera.GetViewMatrix();

    auto render_pass = BeginGPURenderPass(command_buffer, texture, true, m_depth_texture.Get());

    // Objects
    SDL_BindGPUGraphicsPipeline(render_pass, m_object_pipeline->Get());
    for (auto object : m_objects) {
        mat4 mvp = projection * view * object->transform;
        m_object_pipeline->PushVSUniform(command_buffer, "MVP", mvp);

        BindVertexAndIndexBuffers(render_pass, object->model->vertex_buffer, object->model->index_buffer);
        BindGPUFragmentSamplers(render_pass, GPUSamplerBinding{ .texture = object->model->texture, .sampler = m_object_sampler});
        SDL_DrawGPUIndexedPrimitives(render_pass, object->model->indices_num, 1, 0, 0, 0);

    }

    // Object normals
    if (m_normals.enable) {
        SDL_BindGPUGraphicsPipeline(render_pass, m_normals.pipeline->Get());
        m_normals.pipeline->PushVSUniform(command_buffer, "Camera", Normals::VSCamera{
            .view_proj  = projection * view,
            .cam_pos    = m_camera.GetPosition(),
        });
        m_normals.settings.resolution = vec2(width, height);
        m_normals.pipeline->PushVSUniform(command_buffer, "Settings", m_normals.settings);
        m_normals.pipeline->PushFSUniform(command_buffer, "Color", m_normals.color);

        for (auto& object : m_objects) {
            m_normals.pipeline->PushVSUniform(command_buffer, "Model", object->transform);
            SDL_DrawGPUPrimitives(render_pass, 6, object->model->vertices_num, 0, 0);
        }
    }

    // Object vertices
    if (m_points.enable) {
        SDL_BindGPUGraphicsPipeline(render_pass, m_points.pipeline->Get());
        m_points.pipeline->PushVSUniform(command_buffer, "Camera", Points::VSCamera{
            .view_proj  = projection * view,
            .cam_pos    = m_camera.GetPosition(),
        });
        m_points.settings.resolution = vec2(width, height);
        m_points.pipeline->PushVSUniform(command_buffer, "Settings", m_points.settings);
        m_points.pipeline->PushFSUniform(command_buffer, "Color", m_points.color);

        BindGPUFragmentSamplers(render_pass, GPUSamplerBinding{ m_depth_texture.GetUnique(), m_object_sampler });

        for (auto& object : m_objects) {
            m_points.pipeline->PushVSUniform(command_buffer, "Model", object->transform);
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

