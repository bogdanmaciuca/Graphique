#pragma once

constexpr double FIXED_TIMESTEP = 0.01666; // 60Hz

using FixedUpdateFunc = std::function<void(float dt)>;
using VariableUpdateFunc = std::function<void(
    float dt,
    SDL_GPUCommandBuffer* command_buffer,
    SDL_GPUTexture* swapchain_texture,
    u32 swapchain_width,
    u32 swapchain_height
)>;
using OnEventFunc = std::function<bool(const SDL_Event& event)>;

struct MainLoopCallbacks {
    OnEventFunc        on_event;
    FixedUpdateFunc    fixed_update;
    VariableUpdateFunc variable_update;
};

void MainLoop(SDL_Window* window, SDL_GPUDevice* device, const MainLoopCallbacks& callbacks);

