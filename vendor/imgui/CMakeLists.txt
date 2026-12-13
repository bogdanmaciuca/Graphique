add_library(imgui STATIC
    imgui.cpp
    imgui_draw.cpp
    imgui_tables.cpp
    imgui_widgets.cpp
    backends/imgui_impl_sdl3.cpp
    backends/imgui_impl_sdlgpu3.cpp
)
target_include_directories(imgui PUBLIC
    .
    backends
)
target_link_libraries(imgui PUBLIC SDL3::SDL3)
