#pragma once

// Finds the position of the right most bit and unsets it
template<std::unsigned_integral T>
int PopLSB(T& mask) {
    int pos = std::countr_zero(mask);
    mask &= ~(1 << pos);
    return pos;
}

template<typename T, size_t N, std::unsigned_integral B = u64>
requires std::is_enum_v<T>
struct BitSet {
    B mask = 0;

    constexpr BitSet() noexcept = default;
    constexpr BitSet(T val) noexcept;
    constexpr BitSet(std::initializer_list<T> values) noexcept;

    constexpr operator bool() const;
    constexpr bool Contains(T val) const;
    constexpr bool Contains(BitSet<T, N, B> other) const;

    constexpr bool operator==(const BitSet&) const = default;
    constexpr BitSet operator|(T val) const;
    constexpr BitSet operator|(BitSet<T, N, B> other) const;
    constexpr BitSet operator&(T val) const;
    constexpr BitSet operator&(BitSet<T, N, B> other) const;
    constexpr BitSet& operator|=(T val);
    constexpr BitSet& operator&=(T val);

    struct Iterator;
    Iterator begin();
    Iterator end();
};

// BitSet(T)
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B>::BitSet(T val) noexcept {
    mask = 1ull << (u64)val;
};

// BitSet({T...})
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B>::BitSet(std::initializer_list<T> values) noexcept {
    for (T val : values) {
        mask |= 1ull << (u64)val;
    }
}

// operator bool()
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B>::operator bool() const {
    return static_cast<bool>(mask);
}

// Contains(T)
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr bool BitSet<T, N, B>::Contains(T val) const {
    return static_cast<bool>(*this & val);
}

// Contains(BitSet<T>)
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr bool BitSet<T, N, B>::Contains(BitSet<T, N, B> val) const {
    return static_cast<bool>(*this & val);
}

// operator |
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B> BitSet<T, N, B>::operator|(T val) const {
    BitSet<T, N, B> result = *this;
    result.mask |= 1ull << (u64)val;
    return result;
}

// operator | (BitSet<T>)
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B> BitSet<T, N, B>::operator|(BitSet<T, N, B> other) const {
    BitSet<T, N, B> result = *this;
    result.mask |=  other.mask;
    return result;
}

// operator &
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B> BitSet<T, N, B>::operator&(T val) const {
    BitSet<T, N, B> result = *this;
    result.mask &= 1ull << (u64)val;
    return result;
}

// operator & (BitSet<T>)
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B> BitSet<T, N, B>::operator&(BitSet<T, N, B> other) const {
    BitSet<T, N, B> result = *this;
    result.mask &= other.mask;
    return result;
}

// operator |=
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B>& BitSet<T, N, B>::operator|=(T val) {
    mask |= 1ull << (u64)val;
    return *this;
}

// operator &=
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
constexpr BitSet<T, N, B>& BitSet<T, N, B>::operator&=(T val) {
    mask &= 1ull << (u64)val;
    return *this;
}

// struct Iterator
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
struct BitSet<T, N, B>::Iterator {
    B mask;

    Iterator& operator++() {
        PopLSB(mask);
        return *this;
    }
    T operator*() {
        return static_cast<T>(std::countr_zero(mask));
    }
    bool operator==(const BitSet<T, N, B>::Iterator&) const = default;
};

// Iterator::begin
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
BitSet<T, N, B>::Iterator BitSet<T, N, B>::begin() {
    return Iterator{ .mask = mask };
}

// Iterator::end
template<typename T, size_t N, std::unsigned_integral B>
requires std::is_enum_v<T>
BitSet<T, N, B>::Iterator BitSet<T, N, B>::end() {
    return Iterator{ .mask = 0 };
}

