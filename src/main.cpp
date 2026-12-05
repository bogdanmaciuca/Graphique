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

constexpr f32 DEFAULT_SPHERE_RADIUS = 3.5f;
constexpr f32 DENSITY_SCALE         = 32.0f;
constexpr f32 BRICK_CENTER          = (BRICK_SIZE - 1) * 0.5f;

struct Sphere {
    vec3 center;
    f32  radius;
};

using Spheres = std::array<Sphere, 4>;

Spheres DefaultSpheres() {
    return {{
        { vec3(9.5f, 9.5f, 9.5f), DEFAULT_SPHERE_RADIUS },
        { vec3(9.5f, 5.5f, 5.5f), DEFAULT_SPHERE_RADIUS },
        { vec3(5.5f, 9.5f, 5.5f), DEFAULT_SPHERE_RADIUS },
        { vec3(5.5f, 5.5f, 9.5f), DEFAULT_SPHERE_RADIUS },
    }};
}

vec3 VoxelToWorld(const vec3& p) {
    return (p - vec3(BRICK_CENTER)) * VOXEL_WORLD_SIZE;
}

vec3 WorldToVoxel(const vec3& p) {
    return p / VOXEL_WORLD_SIZE + vec3(BRICK_CENTER);
}

Brick MakeSpheresBrick(const Spheres& spheres) {
    Brick brick{};
    for (i32 z = 0; z < BRICK_SIZE; z++) {
        for (i32 y = 0; y < BRICK_SIZE; y++) {
            for (i32 x = 0; x < BRICK_SIZE; x++) {
                const vec3 p(x, y, z);
                f32 density = -1e9f;
                for (const Sphere& sphere : spheres) {
                    density = std::max(
                        density,
                        sphere.radius - glm::length(p - sphere.center)
                    );
                }

                const i32 value = static_cast<i32>(std::lround(density * DENSITY_SCALE));
                brick.density[z * BRICK_SIZE * BRICK_SIZE + y * BRICK_SIZE + x] =
                    static_cast<i8>(std::clamp(value, -127, 127));
            }
        }
    }

    return brick;
}

bool SpheresImGuiSection(Spheres& spheres) {
    bool changed = false;

    if (ImGui::CollapsingHeader("Spheres", ImGuiTreeNodeFlags_DefaultOpen)) {
        for (i32 i = 0; i < static_cast<i32>(spheres.size()); i++) {
            ImGui::PushID(i);
            ImGui::Text("Sphere %d", i + 1);

            changed |= ImGui::DragFloat3(
                "Center",
                glm::value_ptr(spheres[i].center),
                0.05f
            );
            changed |= ImGui::DragFloat(
                "Radius",
                &spheres[i].radius,
                0.05f,
                0.1f,
                8.0f
            );

            ImGui::PopID();
        }

        if (ImGui::Button("Reset spheres")) {
            spheres = DefaultSpheres();
            changed = true;
        }
    }

    return changed;
}

bool DrawSphereGizmos(Spheres& spheres, const mat4& view, const mat4& projection) {
    bool changed = false;

    for (i32 i = 0; i < static_cast<i32>(spheres.size()); i++) {
        ImGuizmo::PushID(i);

        mat4 gizmo = glm::translate(mat4(1.0f), VoxelToWorld(spheres[i].center));
        if (ImGuizmo::Manipulate(
            glm::value_ptr(view),
            glm::value_ptr(projection),
            ImGuizmo::TRANSLATE,
            ImGuizmo::WORLD,
            glm::value_ptr(gizmo)
        )) {
            spheres[i].center = WorldToVoxel(vec3(gizmo[3]));
            changed = true;
        }

        ImGuizmo::PopID();
    }

    return changed;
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

    Spheres spheres = DefaultSpheres();
    Brick brick = MakeSpheresBrick(spheres);
    Mesher mesher;
    BenchmarkMesher(brick, mesher);
    bool spheres_dirty = false;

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
            if (control_panel_and_scene.SceneIsFocused() &&
                !ImGuizmo::IsUsingAny() &&
                !ImGuizmo::IsOver()) {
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
            spheres_dirty |= SpheresImGuiSection(spheres);
            control_panel_and_scene.EndControlPanel();

            control_panel_and_scene.BeginScene();

            const ImVec2 scene_pos  = control_panel_and_scene.GetScenePos();
            const ImVec2 scene_size = control_panel_and_scene.GetSceneSize();

            if (scene_size.x > 0.0f && scene_size.y > 0.0f) {
                ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
                ImGuizmo::SetRect(scene_pos.x, scene_pos.y, scene_size.x, scene_size.y);
                ImGuizmo::SetOrthographic(false);

                const mat4 view = renderer.GetViewMatrix();
                const mat4 projection = renderer.GetProjectionMatrix(
                    static_cast<u32>(scene_size.x),
                    static_cast<u32>(scene_size.y)
                );

                spheres_dirty |= DrawSphereGizmos(spheres, view, projection);
            }

            if (spheres_dirty) {
                brick = MakeSpheresBrick(spheres);
                mesher.Mesh(brick);
                renderer.UploadVoxelMesh(
                    command_buffer,
                    mesher.GetVertices(),
                    mesher.GetIndices()
                );
                spheres_dirty = false;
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

