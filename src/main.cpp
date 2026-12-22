#include "core/helpers/imgui.hpp"
#include "core/helpers/gpu.hpp"
#include "core/input.hpp"
#include "core/log.hpp"
#include "core/main_loop.hpp"
#include "core/timer.hpp"
#include "renderer/renderer.hpp"
#include "voxels/brick.hpp"

int main() {
    GPUContext context("Voxelino", 1200, 800);
    ImGuiHelper imgui;

    const bool* keys = SDL_GetKeyboardState(nullptr);

    auto scene_texture = GPUTextureEx::Create({
        .format = SDL_GetGPUSwapchainTextureFormat(g_device, g_window),
        .usage  = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
    }, true).value();
    ControlPanelAndScene control_panel_and_scene(scene_texture);

    AssetManager asset_manager;
    auto* command_buffer = SDL_AcquireGPUCommandBuffer(g_device);
    AssetRef<Model> pistollo = asset_manager.LoadModel("assets/models/pistollo.glb", command_buffer).value();
    AssetRef<Sprite> sun = asset_manager.LoadSprite("assets/sprites/sun.png", command_buffer).value();
    SubmitGPUCommandBufferAndWait(command_buffer);

    Renderer renderer(asset_manager,scene_texture.GetFormat());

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
            asset_manager.ReloadAssetsIfModified(command_buffer);

            if (control_panel_and_scene.SceneIsFocused() && !ImGuizmo::IsUsingAny()) {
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
            GenerateImGuiFor<true>(renderer, "Renderer");
            control_panel_and_scene.EndControlPanel();

            control_panel_and_scene.BeginScene();

            RenderList render_list;
            render_list.Append(pistollo->MakeRenderCommand(mat4(1.0f), { RCF_WIREFRAME, RCF_VERTICES }));
            render_list.Append(pistollo->MakeRenderCommand(
                glm::translate(glm::rotate(mat4(1.0f), 1.7f, vec3(1.0f)), vec3(1, 0, 0)),
                { RCF_MESH, RCF_NORMALS }
            ));
            render_list.Append(RenderCommand{
                .transform = glm::translate(mat4(1.0f), vec3(3.0f, 3.0f, 3.0f)),
                .texture   = sun->texture,
                .flags     = { RCF_SPRITE },
                .size      = vec2(50.0f),
            });
            renderer.PushRenderList(render_list);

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

