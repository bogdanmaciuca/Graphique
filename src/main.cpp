#include "core/helpers/imgui.hpp"
#include "core/helpers/gpu.hpp"
#include "core/input.hpp"
#include "core/log.hpp"
#include "core/main_loop.hpp"
#include "core/timer.hpp"
#include "renderer/renderer.hpp"
#include "voxels/brick.hpp"

struct Chunk {
    Brick data;
    Model model;

    Chunk() {
        model = Model::Create(
            sizeof(Vertex) * (BRICK_SIZE-2) * (BRICK_SIZE-2) * (BRICK_SIZE-2),
            3 * sizeof(u32) * (BRICK_SIZE-1) * (BRICK_SIZE-1) * (BRICK_SIZE-1)
        ).value();
    }
};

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
    Renderer renderer(asset_manager,scene_texture.GetFormat());

    ivec3 chunks_num = ivec3(4, 2, 4);
    std::array<Chunk, 32> chunks;

    FastNoiseLite noise;
    noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    {
        Timer timer;
        float sum = 0;
        for (auto& chunk : chunks) {
            for (int x = 0; x < BRICK_SIZE; x++) {
                for (int y = 0; y < BRICK_SIZE; y++) {
                    for (int z = 0; z < BRICK_SIZE; z++) {
                        float val = noise.GetNoise<float>(x, y, z);
                        sum += val;
                        // LogInfo("{}", val);
                    }
                }
            }
        }
    }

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
            asset_manager.ReloadAssetsIfModified();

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

            for (int x = 0; x < chunks.size(); x++) {
                for (int y = 0; y < 1; y++) {
                    for (int z = 0; z < 1; z++) {
                        renderer.PushObject({
                            .model = &chunks[z * chunks_num.x * chunks_num.y + y * chunks_num.x * x].model,
                            .transform = glm::translate(mat4(1), vec3(x, y, z))
                        });
                    }
                }
            }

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

