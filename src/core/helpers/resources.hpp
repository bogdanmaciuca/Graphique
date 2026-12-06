#pragma once

extern SDL_GPUDevice* g_device;
extern SDL_Window*    g_window;

//
// RAII for the globals `g_device` and `g_window`. Should only be defined
// once and should encompass the whole scope of the application
//
struct GPUContext {
    GPUContext(const std::string& title, int width, int height);
    ~GPUContext();
    GPUContext(const GPUContext&) = delete;
    GPUContext& operator=(const GPUContext&) = delete;
    GPUContext(GPUContext&&) = delete;
    GPUContext& operator=(GPUContext&&) = delete;
};

