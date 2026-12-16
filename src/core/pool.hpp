#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

struct PoolHandle {
    u32 idx;
    u32 gen;
    bool operator==(const PoolHandle&) const = default;
};

template<typename T>
struct Pool;

template<typename T>
struct PoolRef {
    PoolHandle handle;
    Pool<T>&   pool;

    T& Get() {
        return pool[handle];
    }
};

/*
* Warning:
* References to an object are not valid after a resize.
*
* Implementation notes:
* Uses two vectors: elements and free list.
* Removed objects are only tombstoned; their `T` is kept alive until the slot
* is reused by `Add` (or until the pool is destroyed).
*/
template<typename T>
struct Pool {
    using Handle = PoolHandle;
    using Index  = decltype(Handle::idx);
    using Gen    = decltype(Handle::gen);
    using Ref    = PoolRef<T>;

    struct Iterator;

    Pool() = default;
    Pool(size_t capacity);

    template<typename... Args>
    [[nodiscard]] Handle Add(Args&&... args);

    template<typename... Args>
    [[nodiscard]] Ref AddRef(Args&&... args);

    [[nodiscard]] std::optional<T&> Get(const Handle& handle);
    [[nodiscard]] std::optional<const T&> Get(const Handle& handle) const;

    [[nodiscard]] T& operator[](Handle handle);
    [[nodiscard]] const T& operator[](Handle handle) const;

    bool Remove(Handle handle);
    Iterator Remove(const Iterator& iter);

    size_t ActiveNum() const { return m_active_num; }
    size_t Capacity() const { return m_vec.capacity(); }

    bool IsActive(Index idx) const;
    bool IsActiveUnsafe(Index idx) const;

    Iterator begin();
    Iterator end();
private:
    struct Pair {
        T   obj;
        Gen gen;

        template<typename... Args>
        Pair(Args&&... args) : obj(std::forward<Args>(args)...), gen(1) {}
    };

    std::vector<Pair>  m_vec;
    std::vector<Index> m_free;
    size_t             m_active_num = 0;
};

template<typename T>
Pool<T>::Pool(size_t capacity) {
    m_vec.reserve(capacity);
}

template<typename T>
template<typename... Args>
typename Pool<T>::Handle Pool<T>::Add(Args&&... args) {
    Index idx;
    Gen   gen;
    if (m_free.empty()) {
        idx = static_cast<Index>(m_vec.size());
        gen = 1;
        m_vec.emplace_back(std::forward<Args>(args)...);
    }
    else {
        idx = m_free.back();
        m_free.pop_back();
        gen = ++m_vec[idx].gen;

        m_vec[idx].obj.~T();
        std::construct_at(&m_vec[idx].obj, std::forward<Args>(args)...);
    }

    m_active_num++;
    return Handle{ .idx = idx, .gen = gen };
}

template<typename T>
template<typename... Args>
typename Pool<T>::Ref Pool<T>::AddRef(Args&&... args) {
    return PoolRef<T>{
        .handle = Add(std::forward<Args>(args)...),
        .pool   = *this,
    };
}

template<typename T>
std::optional<T&> Pool<T>::Get(const Handle& handle) {
    if (handle.idx >= m_vec.size()) {
        return std::nullopt;
    }

    Pair& p = m_vec[handle.idx];
    if (handle.gen != p.gen) {
        return std::nullopt;
    }

    return p.obj;
}

template<typename T>
std::optional<const T&> Pool<T>::Get(const Handle& handle) const {
    if (handle.idx >= m_vec.size()) {
        return std::nullopt;
    }

    const Pair& p = m_vec[handle.idx];
    if (handle.gen != p.gen) {
        return std::nullopt;
    }

    return p.obj;
}

template<typename T>
T& Pool<T>::operator[](Handle handle) {
    assert(handle.idx < m_vec.size());

    Pair& p = m_vec[handle.idx];
    assert(handle.gen == p.gen);
    return p.obj;
}

template<typename T>
const T& Pool<T>::operator[](Handle handle) const {
    assert(handle.idx < m_vec.size());

    const Pair& p = m_vec[handle.idx];
    assert(handle.gen == p.gen);
    return p.obj;
}

template<typename T>
bool Pool<T>::Remove(Handle handle) {
    if (handle.idx >= m_vec.size()) {
        return false;
    }

    Pair& p = m_vec[handle.idx];
    if (handle.gen != p.gen) {
        return false;
    }

    p.gen++;
    m_free.push_back(handle.idx);

    m_active_num--;
    return true;
}

template<typename T>
typename Pool<T>::Iterator Pool<T>::Remove(const typename Pool<T>::Iterator& iter) {
    assert(iter.idx < m_vec.size());
    Pair& p = m_vec[iter.idx];

    p.gen++;
    m_free.push_back(iter.idx);

    m_active_num--;

    Iterator next = iter;
    ++next;
    return next;
}

template<typename T>
bool Pool<T>::IsActive(Index idx) const {
    if (idx >= m_vec.size()) {
        return false;
    }
    return m_vec[idx].gen % 2 != 0;
}

template<typename T>
bool Pool<T>::IsActiveUnsafe(Index idx) const {
    return m_vec[idx].gen % 2 != 0;
}

template<typename T>
struct Pool<T>::Iterator {
    using iterator_category = std::forward_iterator_tag;
    using value_type        = T;
    using difference_type   = std::ptrdiff_t;
    using pointer           = T*;
    using reference         = T&;

    Pool* m_pool;
    Index idx;

    reference operator*() const { return m_pool->m_vec[idx].obj; }
    pointer   operator->() const { return &m_pool->m_vec[idx].obj; }

    Iterator& operator++() {
        do {
            ++idx;
        } while (static_cast<size_t>(idx) < m_pool->m_vec.size() && !m_pool->IsActiveUnsafe(idx));
        return *this;
    }

    bool operator==(const Iterator& other) const { return idx == other.idx; }
    bool operator!=(const Iterator& other) const { return idx != other.idx; }
};

template<typename T>
typename Pool<T>::Iterator Pool<T>::begin() {
    Index start = 0;
    while (static_cast<size_t>(start) < m_vec.size() && !IsActiveUnsafe(start)) {
        ++start;
    }
    return Iterator{ this, start };
}

template<typename T>
typename Pool<T>::Iterator Pool<T>::end() {
    return Iterator{ this, static_cast<Index>(m_vec.size()) };
}
