#include "imgui.hpp"

// #include "../../../vendor/imgui/imgui.h"

ImGuiHelper::ImGuiHelper() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplSDL3_InitForSDLGPU(g_window);
    ImGui_ImplSDLGPU3_InitInfo init_info = {
        .Device            = g_device,
        .ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(g_device, g_window)
    };
    ImGui_ImplSDLGPU3_Init(&init_info);
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
}

ImGuiHelper::~ImGuiHelper() {
    SDL_WaitForGPUIdle(g_device);
    ImGui_ImplSDL3_Shutdown();
    ImGui_ImplSDLGPU3_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiHelper::NewFrame() {
    ImGui_ImplSDLGPU3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();
}

void ImGuiHelper::EndFrame() {
    ImGui::Render();
}

void ImGuiHelper::DispatchRenderPass(SDL_GPUCommandBuffer* command_buffer, SDL_GPUTexture* texture, u32 width, u32 height, bool clear) {
    ImDrawData* draw_data = ImGui::GetDrawData();
    if (draw_data && draw_data->Valid) {
        int fb_w = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x + 0.5f);
        int fb_h = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y + 0.5f);
        if (fb_w > (int)width || fb_h > (int)height) {
            return; // Swapchain is smaller than the ImGui framebuffer this frame (resize transient)
        }
    }

    ImGui_ImplSDLGPU3_PrepareDrawData(ImGui::GetDrawData(), command_buffer);

    auto render_pass = BeginGPURenderPass(command_buffer, texture, clear);
    ImGui_ImplSDLGPU3_RenderDrawData(ImGui::GetDrawData(), command_buffer, render_pass);
    SDL_EndGPURenderPass(render_pass);
}

ControlPanelAndScene::ControlPanelAndScene(GPUTextureEx& scene_texture) :
    m_scene_texture(scene_texture),
    m_dockspace_id(ImHashStr("DockSpace"))
{
    ImGuizmo::GetStyle().HatchedAxisLineThickness = 0.0f;
}

void ControlPanelAndScene::BeginControlPanel() {
    static auto do_once = std::invoke([this]() {
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::DockBuilderRemoveNode(m_dockspace_id);
        ImGui::DockBuilderAddNode(m_dockspace_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(m_dockspace_id, viewport->WorkSize);

        ImGuiID central_id = m_dockspace_id;
        ImGuiID left_id = ImGui::DockBuilderSplitNode(
            central_id, ImGuiDir_Left, 0.25f, nullptr, &central_id);

        ImGui::DockBuilderDockWindow("Control Panel", left_id);
        ImGui::DockBuilderDockWindow("Simulation", central_id);
        ImGui::DockBuilderFinish(m_dockspace_id);

        return 0;
    });

    ImGui::DockSpaceOverViewport(
        m_dockspace_id,
        ImGui::GetMainViewport(),
        ImGuiDockNodeFlags_PassthruCentralNode
    );

    ImGui::Begin("Control Panel", nullptr, 0);
}

void ControlPanelAndScene::EndControlPanel() {
    ImGui::End();
}

void ControlPanelAndScene::BeginScene() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("Simulation", nullptr, 0);

    m_scene_is_focused = ImGui::IsWindowHovered();
    m_scene_pos = ImGui::GetCursorScreenPos();
    m_scene_size = ImGui::GetContentRegionAvail();

    ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
    ImGuizmo::SetRect(m_scene_pos.x, m_scene_pos.y, m_scene_size.x, m_scene_size.y);

    m_scene_texture.Resize(m_scene_size.x, m_scene_size.y);
    ImGui::Image(
        (ImTextureID)m_scene_texture.Get(),
        ImVec2(m_scene_texture.GetWidth(), m_scene_texture.GetHeight())
    );
}

void ControlPanelAndScene::EndScene() {
    ImGui::End();
    ImGui::PopStyleVar(2);
}

