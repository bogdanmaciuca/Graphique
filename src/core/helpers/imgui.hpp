#pragma once
#include "core/helpers/gpu.hpp"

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
