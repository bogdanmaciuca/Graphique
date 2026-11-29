#include "camera.hpp"
#include "helpers.hpp"
#include "log.hpp"
#include "main_loop.hpp"
#include "model_loader.hpp"
#include "util.hpp"

constexpr int WND_W = 1200;
constexpr int WND_H = 800;

int main() {
    Window window = CreateWindow("Voxelino", WND_W, WND_H).value();
    GPUDevice device = CreateGPUDevice().value();
    SDL_ClaimWindowForGPUDevice(device.get(), window.get());

    ImGuiHelper imgui(window.get(), device.get());

    ModelLoader model_loader(device.get());

    Camera camera;
    const bool* keys = SDL_GetKeyboardState(nullptr);

    auto scene_texture = GPUTextureEx::Create(device.get(), {
        .format = SDL_GetGPUSwapchainTextureFormat(device.get(), window.get()),
        .usage  = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width  = WND_W,
        .height = WND_H,
    }).value();

    auto depth_texture = GPUTextureEx::Create(device.get(), {
        .format = SDL_GPU_TEXTUREFORMAT_D16_UNORM,
        .usage  = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        .width  = WND_W,
        .height = WND_H,
    }).value();

    SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(device.get());
    Model model = model_loader.Load(command_buffer, "models/cornell_box/scene.gltf").value();
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(command_buffer);

    SDL_WaitForGPUFences(device.get(), true, &fence, 1);
    SDL_ReleaseGPUFence(device.get(), fence);

    SDL_GPUColorTargetDescription swapchain_color_target = {
        .format = SDL_GetGPUSwapchainTextureFormat(device.get(), window.get()),
        .blend_state = {
            .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
            .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            .color_blend_op        = SDL_GPU_BLENDOP_ADD,
            .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
            .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            .alpha_blend_op        = SDL_GPU_BLENDOP_ADD,
            .enable_blend          = true,
        }
    };
    auto pipeline = GPUGraphicsPipelineEx::Create(device.get(), "shaders/basic.glsl", {
        .depth_stencil_state = {
            .compare_op = SDL_GPU_COMPAREOP_LESS,
            .enable_depth_test = true,
            .enable_depth_write = true,
        },
        .target_info = {
            .color_target_descriptions = &swapchain_color_target,
            .num_color_targets = 1,
            .depth_stencil_format = depth_texture.GetCreateInfo().format,
            .has_depth_stencil_target = true,
        },
    }).value();

    bool scene_is_focused = true;
    MainLoop(window.get(), device.get(), {
        .on_event = [&](const SDL_Event& event) -> bool {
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
            if (scene_is_focused) {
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

            imgui.ControlPanelAndScene(scene_texture, [&]() {
                ImGui::Text("Hello boi");
            }, &scene_is_focused);
            depth_texture.Resize(scene_texture.GetCreateInfo().width, scene_texture.GetCreateInfo().height);

            // Push uniforms
            auto scene_info = scene_texture.GetCreateInfo();
            float aspect = (float)scene_info.width / (float)scene_info.height;
            mat4 view_proj = glm::perspective(glm::radians(45.0f), aspect, 0.001f, 100.0f) * camera.GetViewMatrix();
            SDL_PushGPUVertexUniformData(command_buffer, 0, &view_proj, sizeof(view_proj));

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

    SDL_ReleaseWindowFromGPUDevice(device.get(), window.get());
}

