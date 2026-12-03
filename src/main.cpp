#include "camera.hpp"
#include "helpers.hpp"
#include "log.hpp"
#include "main_loop.hpp"
#include "model_loader.hpp"
#include "renderer.hpp"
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
    }, true).value();

    ControlPanelAndScene control_panel_and_scene(scene_texture);
    ImGuizmo::GetStyle().HatchedAxisLineThickness = 0.0f;

    Renderer renderer(scene_texture.GetFormat());

    MainLoop({
        .on_event = [&](const SDL_Event& event) -> bool {
            if (event.type == SDL_EVENT_MOUSE_WHEEL && control_panel_and_scene.SceneIsFocused()) {
                renderer.ModifyFOV(-event.wheel.y);
                return true;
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
            if (control_panel_and_scene.SceneIsFocused() && !ImGuizmo::IsUsing()) {
                renderer.ProcessCameraInput([&](Camera& cam) {
                    if (control_panel_and_scene.SceneIsFocused()) {
                        // Mouse
                        vec2 delta = GetMouseDelta();
                        if (LeftMouseButtonDown()) {
                            cam.ProcessMouseMovement(delta.x, -delta.y);
                        }

                        // Keyboard
                        if (keys[SDL_SCANCODE_W]) cam.ProcessKeyboard(CameraMovement::Forward, dt);
                        else if (keys[SDL_SCANCODE_S]) cam.ProcessKeyboard(CameraMovement::Backward, dt);
                        if (keys[SDL_SCANCODE_A]) cam.ProcessKeyboard(CameraMovement::Left, dt);
                        else if (keys[SDL_SCANCODE_D]) cam.ProcessKeyboard(CameraMovement::Right, dt);

                    }
                });
            }

            imgui.NewFrame();

            control_panel_and_scene.BeginControlPanel();
            renderer.ImGuiSection();
            control_panel_and_scene.EndControlPanel();

            control_panel_and_scene.BeginScene();
            renderer.RenderFrame(
                command_buffer,
                scene_texture.Get(),
                scene_texture.GetWidth(),
                scene_texture.GetHeight()
            );
            control_panel_and_scene.EndScene();
            imgui.EndFrame();

            imgui.DispatchRenderPass(command_buffer, swapchain_texture, swapchain_width, swapchain_height, true);
        }
    });
}

