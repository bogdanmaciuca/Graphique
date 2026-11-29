#include "main_loop.hpp"

#include "log.hpp"

void MainLoop(SDL_Window* window, SDL_GPUDevice* device, const MainLoopCallbacks& callbacks) {
    bool  running      = true;
    float timestep     = FIXED_TIMESTEP;
    auto  current_time = std::chrono::high_resolution_clock::now();
    float accumulator  = 0.0f;

    while (running) {
        auto new_time = std::chrono::high_resolution_clock::now();
        float frame_time = std::chrono::duration<float>(new_time - current_time).count();
        current_time = new_time;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // Hand over event to ImGui
            ImGui_ImplSDL3_ProcessEvent(&event);

            // User callback. Don't handle event here if user handled it already.
            if (callbacks.on_event(event)) continue;

            // Handle events not handled by ImGui or the user
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
            }
        }

        accumulator += frame_time;
        while (accumulator >= timestep) {
            if (callbacks.fixed_update)
                callbacks.fixed_update(timestep);
            accumulator -= timestep;
        }

        if (callbacks.variable_update) {
            SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(device);
            SDL_GPUTexture* swapchain_texture;
            u32 swapchain_width, swapchain_height;
            if (!SDL_WaitAndAcquireGPUSwapchainTexture(
                command_buffer,
                window,
                &swapchain_texture,
                &swapchain_width,
                &swapchain_height
            )) {
                LogError("Could not acquire swapchain texture: {}", SDL_GetError());
            }

            if (swapchain_texture) {
                callbacks.variable_update(frame_time, command_buffer, swapchain_texture, swapchain_width, swapchain_height);
            }
            SDL_SubmitGPUCommandBuffer(command_buffer);
        }
    }
}

