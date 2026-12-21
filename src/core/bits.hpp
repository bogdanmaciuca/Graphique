#pragma once

inline void* AlignPtrUp(void *ptr, size_t align) {
    assert(align != 0 && (align & (align - 1)) == 0);

    const auto addr = reinterpret_cast<std::uintptr_t>(ptr);
    const auto mask = static_cast<std::uintptr_t>(align) - 1;
    return reinterpret_cast<void *>((addr + mask) & ~mask);
}

inline bool IsAligned(const void *ptr, std::size_t align) {
    assert(align != 0 && (align & (align - 1)) == 0);
    return (reinterpret_cast<std::uintptr_t>(ptr) & (align - 1)) == 0;
}

