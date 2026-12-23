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


//
// Using C++26 reflection to generate ImGui::* commands for POD structs
//

struct IGIgnore_t {};
constexpr IGIgnore_t IGIgnore{};

struct IGIgnoreByDefault_t {};
constexpr IGIgnoreByDefault_t IGIgnoreByDefault{};

struct IGEnable_t {};
constexpr IGEnable_t IGEnable{};

struct IGReadonly_t {};
constexpr IGReadonly_t IGReadonly{};

struct IGFlat_t {};
constexpr IGFlat_t IGFlat{};

struct IGRange {
    float min = 0.0f, max = 0.0f;
    float speed = 1.0f;
    constexpr IGRange() = default;
    constexpr IGRange(float min, float max, float speed = 0.0f) :
        min(min), max(max), speed(speed)
    {
        if (speed == 0.0f) {
            speed = abs(max - min) / 200.0f;
        }
    }
};

struct IGColor3_t {};
constexpr IGColor3_t IGColor3{};

struct IGColor4_t {};
constexpr IGColor4_t IGColor4{};

struct IGLabel {
    char buf[64]{};
    size_t size = 0;
    constexpr IGLabel() = default;
    constexpr IGLabel(std::string_view str) {
        size = str.size() < sizeof(buf) - 1 ? str.size() : sizeof(buf) - 1;
        for (size_t i = 0; i < size; ++i) {
            buf[i] = str[i];
        }
        buf[size] = '\0';
    }
    constexpr std::string_view View() const {
        return std::string_view(&buf[0], size);
    }
};

template<typename T>
consteval auto StaticArrayOfFields() {
    return std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::unchecked()));
}

// Returns true if a single annotation `ann` is present. throws at compile
// time if multiple such annotations exist
consteval bool HasAnnotation(std::meta::info r, auto ann) {
    const size_t n = std::meta::annotations_of_with_type(r, ^^std::remove_cvref_t<decltype(ann)>).size();
    if (n > 1) {
        throw "Expected at most 1 annotation of any type";
    }
    return n == 1;
}

// If `r` is of any of the types in `Ts...` it returns true
template<typename... Ts>
consteval bool IsOfType(std::meta::info r) {
    return ((std::meta::type_of(r) == std::meta::dealias(^^Ts)) || ...);
}

template<typename T>
consteval auto GetAnnotation(std::meta::info r) {
    auto annotations = std::meta::annotations_of_with_type(r, ^^T);
    if (annotations.empty()) {
        throw "GetAnnotation expects an annotation of the given type";
    }
    if (annotations.size() > 1) {
        throw "GetAnnotation expects at most one annotation of the give type";
    }
    return std::meta::extract<T>(annotations[0]);
}

// If no `section_label` is available, then submit ImGui commands without
// enclosing section.
// Otherwise, submit `TreeNodeEx` first and then `TreePop` at the end
template<bool IgnoreByDefault = false, typename T>
void GenerateImGuiFor(T& v, const char* section_label = nullptr) {
    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_Framed |
        ImGuiTreeNodeFlags_SpanAvailWidth |
        ImGuiTreeNodeFlags_DrawLinesToNodes;
    if (!section_label || ImGui::TreeNodeEx(section_label, flags)) {
        template for (constexpr auto member : StaticArrayOfFields<T>()) {
            constexpr bool has_ignore = HasAnnotation(member, IGIgnore);
            constexpr bool has_enable = HasAnnotation(member, IGEnable);
            constexpr bool should_skip = IgnoreByDefault ? !has_enable : has_ignore;

            if constexpr (!should_skip) {
                const char* label;
                if constexpr (HasAnnotation(member, IGLabel{})) {
                    label = std::define_static_string(GetAnnotation<IGLabel>(member).View());
                }
                else {
                    label = std::define_static_string(std::meta::identifier_of(member));
                }

                // IGReadonly (begin)
                if constexpr (HasAnnotation(member, IGReadonly)) {
                    ImGui::BeginDisabled(true);
                }

                // IGColor3
                if constexpr (HasAnnotation(member, IGColor3)) {
                    static_assert(IsOfType<vec3, vec4>(member));
                    ImGui::ColorEdit3(label, &v.[:member:].x);
                }
                // IGColor4
                else if constexpr (HasAnnotation(member, IGColor4)) {
                    static_assert(IsOfType<vec4>(member));
                    ImGui::ColorEdit4(label, &v.[:member:].x);
                }
                // If no tag describing ImGui representation is specified, use defaults
                else {
                    if constexpr (std::meta::is_class_type(std::meta::type_of(member))) {
                        // If the member is itself a struct/class, call this function recursively on it too
                        constexpr bool flat = HasAnnotation(member, IGFlat);
                        GenerateImGuiFor<HasAnnotation(member, IGIgnoreByDefault)>(
                            v.[:member:],
                            flat ? nullptr : label
                        );
                    }
                    else if constexpr (IsOfType<float>(member)) {
                        float min = 0.0f, max = 0.0f, speed = 1.0f;
                        if constexpr (HasAnnotation(member, IGRange{})) {
                            auto r = GetAnnotation<IGRange>(member);
                            min = r.min; max = r.max; speed = r.speed;
                        }
                        ImGui::DragFloat(label, &v.[:member:], speed, min, max);
                    }
                    else if constexpr (IsOfType<vec3>(member)) {
                        ImGui::DragFloat3(label, &v.[:member:].x);
                    }
                    else if constexpr (IsOfType<bool>(member)) {
                        ImGui::Checkbox(label, &v.[:member:]);
                    }
                    else {
                        static_assert(false, "No default ImGui representation for this type");
                    }
                }

                // IGReadonly (end)
                if constexpr (HasAnnotation(member, IGReadonly)) {
                    ImGui::EndDisabled();
                }
            }
        }
        if (section_label) {
            ImGui::TreePop();
        }
    }
}

