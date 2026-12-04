#include <cmath>

#include "core/log.hpp"
#include "core/main_loop.hpp"
#include "core/util.hpp"
#include "core/helpers.hpp"
#include "renderer/renderer.hpp"
#include "voxels/brick.hpp"
#include "voxels/mesher.hpp"

constexpr int WND_W = 1200;
constexpr int WND_H = 800;

namespace {

Brick MakeFourSpheresBrick() {
    constexpr f32 radius        = 3.5f;
    constexpr f32 density_scale = 32.0f;
    const std::array<vec3, 4> centers = {
        vec3(9.5f, 9.5f, 9.5f),
        vec3(9.5f, 5.5f, 5.5f),
        vec3(5.5f, 9.5f, 5.5f),
        vec3(5.5f, 5.5f, 9.5f),
    };

    Brick brick{};
    for (i32 z = 0; z < BRICK_SIZE; z++) {
        for (i32 y = 0; y < BRICK_SIZE; y++) {
            for (i32 x = 0; x < BRICK_SIZE; x++) {
                const vec3 p(x, y, z);
                f32 density = -1e9f;
                for (const vec3& center : centers) {
                    density = std::max(density, radius - glm::length(p - center));
                }

                const i32 value = static_cast<i32>(std::lround(density * density_scale));
                brick.density[z * BRICK_SIZE * BRICK_SIZE + y * BRICK_SIZE + x] =
                    static_cast<i8>(std::clamp(value, -127, 127));
            }
        }
    }

    return brick;
}

void BenchmarkMesher(const Brick& brick, Mesher& mesher) {
    constexpr i32 runs = 10;
    f64 total_ms = 0.0;

    for (i32 i = 0; i < runs; i++) {
        const auto start = std::chrono::steady_clock::now();
        mesher.Mesh(brick);
        const auto end = std::chrono::steady_clock::now();
        total_ms += std::chrono::duration<f64, std::milli>(end - start).count();
    }

    LogInfo(
        "Mesher average over {} runs: {:.3f} ms ({} vertices, {} indices)",
        runs,
        total_ms / static_cast<f64>(runs),
        mesher.GetVertices().size(),
        mesher.GetIndices().size()
    );
}

} // namespace

int main() {
    GPUContext context("Voxelino", WND_W, WND_H);
    ImGuiHelper imgui;

    Brick brick = MakeFourSpheresBrick();
    Mesher mesher;
    BenchmarkMesher(brick, mesher);

    const bool* keys = SDL_GetKeyboardState(nullptr);

    mat4 model_transform = mat4(1.0f);

    auto scene_texture = GPUTextureEx::Create({
        .format = SDL_GetGPUSwapchainTextureFormat(g_device, g_window),
        .usage  = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
    }, true).value();

    ControlPanelAndScene control_panel_and_scene(scene_texture);
    ImGuizmo::GetStyle().HatchedAxisLineThickness = 0.0f;

    Renderer renderer(scene_texture.GetFormat());

    SDL_GPUCommandBuffer* upload_command_buffer = SDL_AcquireGPUCommandBuffer(g_device);
    renderer.UploadVoxelMesh(upload_command_buffer, mesher.GetVertices(), mesher.GetIndices());
    SubmitGPUCommandBufferAndWait(upload_command_buffer);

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

