#include "camera.hpp"
#include "helpers.hpp"
#include "log.hpp"
#include "main_loop.hpp"
#include "model_loader.hpp"
#include "util.hpp"

constexpr int WND_W = 1200;
constexpr int WND_H = 800;

int main() {
    GPUContext context("Voxelino", WND_W, WND_H);
    ImGuiHelper imgui;
    ModelLoader model_loader;

    Camera camera;
    const bool* keys = SDL_GetKeyboardState(nullptr);

    mat4 model_transform = mat4(1.0f);

    auto scene_texture = GPUTextureEx::Create({
        .format = SDL_GetGPUSwapchainTextureFormat(g_device, g_window),
        .usage  = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width  = WND_W,
        .height = WND_H,
    }).value();
    ControlPanelAndScene control_panel_and_scene(scene_texture);
    ImGuizmo::GetStyle().HatchedAxisLineThickness = 0.0f;

    auto depth_texture = GPUTextureEx::Create({
        .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        .usage  = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        .width  = WND_W,
        .height = WND_H,
    }).value();

    SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(g_device);
    Model model = model_loader.Load(command_buffer, "models/cornell_box/scene.gltf").value();
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(command_buffer);

    SDL_WaitForGPUFences(g_device, true, &fence, 1);
    SDL_ReleaseGPUFence(g_device, fence);

    SDL_GPUColorTargetDescription swapchain_color_target = {
        .format      = SDL_GetGPUSwapchainTextureFormat(g_device, g_window),
        .blend_state = GenerateBlendState(BSC_ORDERED_TRANSPARENCY)
    };
    auto pipeline = GPUGraphicsPipelineEx::Create("shaders/basic.glsl", {
        .depth_stencil_state = {
            .compare_op = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &swapchain_color_target,
            .num_color_targets = 1,
            .depth_stencil_format = depth_texture.GetFormat(),
            .has_depth_stencil_target = true,
        },
    }).value();

    MainLoop({
        .on_event = [&](const SDL_Event& event) -> bool {
            if (event.type == SDL_EVENT_MOUSE_WHEEL) {
                // Zoom
            }
            return false;
        },

        .fixed_update = [&](float dt) {
        },

        .variable_update = [&](
            float dt,
            SDL_GPUCommandBuffer* command_buffer,
            SDL_GPUTexture* swapchain_texture,
            u32 swapchain_width,
            u32 swapchain_height
        ) {
            auto scene_info = scene_texture.GetCreateInfo();
            float aspect = (float)scene_texture.GetWidth() / scene_texture.GetHeight();
            mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.001f, 100.0f);
            mat4 view = camera.GetViewMatrix();

            const bool gizmo_active = ImGuizmo::IsUsing();

            if (control_panel_and_scene.SceneIsFocused() && !gizmo_active) {
                // Mouse
                vec2 delta = GetMouseDelta();
                if (LeftMouseButtonDown()) {
                    camera.ProcessMouseMovement(delta.x, -delta.y);
                }

                // Keyboard
                if (keys[SDL_SCANCODE_W]) camera.ProcessKeyboard(CameraMovement::Forward, dt);
                else if (keys[SDL_SCANCODE_S]) camera.ProcessKeyboard(CameraMovement::Backward, dt);
                if (keys[SDL_SCANCODE_A]) camera.ProcessKeyboard(CameraMovement::Left, dt);
                else if (keys[SDL_SCANCODE_D]) camera.ProcessKeyboard(CameraMovement::Right, dt);
            }

            imgui.NewFrame();

            control_panel_and_scene.BeginControlPanel();
            ImGui::Text("Hello boi");
            control_panel_and_scene.EndControlPanel();

            control_panel_and_scene.BeginScene();
            const auto image_pos = control_panel_and_scene.GetScenePos();
            const auto image_size = control_panel_and_scene.GetSceneSize();
            ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
            ImGuizmo::SetRect(image_pos.x, image_pos.y, image_size.x, image_size.y);
            ImGuizmo::Manipulate(
                glm::value_ptr(view),
                glm::value_ptr(proj),
                ImGuizmo::TRANSLATE,
                ImGuizmo::WORLD,
                glm::value_ptr(model_transform)
            );
            control_panel_and_scene.EndScene();

            imgui.EndFrame();

            depth_texture.Resize(scene_texture.GetWidth(), scene_texture.GetHeight());

            // Push uniforms
            struct SceneUniforms {
                mat4 mvp;
                mat4 model;
            };
            SceneUniforms uniforms{
                .mvp   = proj * view * model_transform,
                .model = model_transform,
            };
            SDL_PushGPUVertexUniformData(command_buffer, 0, &uniforms, sizeof(uniforms));

            // Render into the offscreen scene texture
            SDL_GPUColorTargetInfo color_target = {
                .texture     = scene_texture.Get(),
                .clear_color = SDL_FColor{0.4f, 0.6f, 0.1f, 1.0f},
                .load_op     = SDL_GPU_LOADOP_CLEAR,
                .store_op    = SDL_GPU_STOREOP_STORE,
                .cycle       = true,
            };
            SDL_GPUDepthStencilTargetInfo depth_target = {
                .texture         = depth_texture.Get(),
                .clear_depth     = 1.0f,
                .load_op         = SDL_GPU_LOADOP_CLEAR,
                .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
                .cycle           = true,
            };
            auto render_pass = SDL_BeginGPURenderPass(command_buffer, &color_target, 1, &depth_target);
            if (model.vertex_count > 0) {
                SDL_BindGPUGraphicsPipeline(render_pass, pipeline.Get());
                SDL_GPUBufferBinding vb = { .buffer = model.vertex_buffer.get(), .offset = 0 };
                SDL_BindGPUVertexBuffers(render_pass, 0, &vb, 1);
                SDL_GPUBufferBinding ib = { .buffer = model.index_buffer.get(), .offset = 0 };
                SDL_BindGPUIndexBuffer(render_pass, &ib, SDL_GPU_INDEXELEMENTSIZE_32BIT);
                SDL_DrawGPUIndexedPrimitives(render_pass, model.index_count, 1, 0, 0, 0);
            }
            SDL_EndGPURenderPass(render_pass);

            imgui.DispatchRenderPass(command_buffer, swapchain_texture, swapchain_width, swapchain_height, true);
        }
    });
}

