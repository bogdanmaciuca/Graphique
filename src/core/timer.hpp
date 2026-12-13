#pragma once
#include "core/log.hpp"

struct Timer {
    Timer(const char* name = std::source_location::current().function_name(), std::source_location loc = std::source_location::current()) :
        m_name(name),
        m_loc(loc),
        m_start(std::chrono::high_resolution_clock::now())
    {
        LogInfo({ "Timer '{}' started", m_loc }, m_name);
    }

    ~Timer() {
        LogInfo({ "Timer '{}' is at {:.2f}ms", m_loc }, m_name, Get());
    }

    void Reset() {
        m_start = std::chrono::high_resolution_clock::now();
        LogInfo({ "Timer '{}' ({}ms) was reset.", m_loc }, m_name, Get());
    };

    template<typename T = f32, typename R = std::milli>
    T Get() {
        return std::chrono::duration<T, R>(std::chrono::high_resolution_clock::now() - m_start).count();
    }
private:
    const char*          m_name;
    std::source_location m_loc;
    std::chrono::high_resolution_clock::time_point m_start;
};

