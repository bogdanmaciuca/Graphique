#pragma once

template<typename T, u32 Width, u32 Height = Width, u32 Depth = Height>
class Grid {
public:
    constexpr static u32 ELEM_COUNT = Width * Height * Depth;

    T& operator[](u32 x, u32 y, u32 z) {
        return m_values[z * Width * Height + y * Width + x];
    }
    T& operator[](const ivec3& location) {
        return m_values[location.z * Width * Height + location.y * Width + location.x];
    }
    const T& operator[](u32 x, u32 y, u32 z) const {
        return m_values[z * Width * Height + y * Width + x];
    }
    const T& operator[](const ivec3& location) const {
        return m_values[location.z * Width * Height + location.y * Width + location.x];
    }
private:
    std::vector<T> m_values;
};

