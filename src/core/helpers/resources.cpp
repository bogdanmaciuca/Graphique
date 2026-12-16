#include "resources.hpp"

#include "core/log.hpp"

SDL_GPUDevice* g_device;
SDL_Window*    g_window;

GPUContext::GPUContext(const std::string& title, int width, int height) {
    g_window = SDL_CreateWindow(title.c_str(), width, height, SDL_WINDOW_RESIZABLE);
    if (g_window == nullptr) {
        LogError("Could not create window: {}. Exitting.", SDL_GetError());
        exit(1);
    }

    g_device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, VX_DEBUG, nullptr);
    if (g_device == nullptr) {
        LogError("Could not create GPU device: {}. Exitting.", SDL_GetError());
        exit(1);
    }

    if (!SDL_ClaimWindowForGPUDevice(g_device, g_window)) {
        LogError("Could not claim window for GPU device: {}", SDL_GetError());
    }
}

GPUContext::~GPUContext() {
    SDL_ReleaseWindowFromGPUDevice(g_device, g_window);
    SDL_WaitForGPUIdle(g_device);
    SDL_DestroyGPUDevice(g_device);
}

