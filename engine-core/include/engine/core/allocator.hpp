#pragma once

// ============================================================================
// Linear / Arena / Pool / Ring allocators – no per-frame heap traffic on hot path
// ============================================================================

#include <cstddef>
#include <cstdint>
#include <new>
#include <utility>
#include <type_traits>
#include <cassert>

namespace engine::core {

// ---------------------------------------------------------------------------
// LinearAllocator – bump pointer, reset at end of frame / scope
// ---------------------------------------------------------------------------
class LinearAllocator {
public:
    LinearAllocator() = default;
    explicit LinearAllocator(std::size_t capacity_bytes) {
        reserve(capacity_bytes);
    }

    ~LinearAllocator() {
        ::operator delete(memory_, std::align_val_t{alignment_});
    }

    LinearAllocator(const LinearAllocator&) = delete;
    LinearAllocator& operator=(const LinearAllocator&) = delete;

    LinearAllocator(LinearAllocator&& other) noexcept {
        memory_   = other.memory_;
        capacity_ = other.capacity_;
        offset_   = other.offset_;
        other.memory_ = nullptr;
        other.capacity_ = other.offset_ = 0;
    }

    void reserve(std::size_t capacity_bytes) {
        if (memory_) {
            ::operator delete(memory_, std::align_val_t{alignment_});
        }
        capacity_ = capacity_bytes;
        offset_   = 0;
        memory_   = static_cast<std::byte*>(
            ::operator new(capacity_, std::align_val_t{alignment_}));
    }

    [[nodiscard]] void* allocate(std::size_t size, std::size_t alignment = 16) noexcept {
        std::size_t current = offset_;
        std::size_t aligned = (current + (alignment - 1)) & ~(alignment - 1);
        if (aligned + size > capacity_) {
            return nullptr; // out of memory – caller must handle
        }
        offset_ = aligned + size;
        return memory_ + aligned;
    }

    template <typename T, typename... Args>
    T* create(Args&&... args) {
        void* mem = allocate(sizeof(T), alignof(T));
        if (!mem) return nullptr;
        return new (mem) T(std::forward<Args>(args)...);
    }

    void reset() noexcept { offset_ = 0; }

    [[nodiscard]] std::size_t used() const noexcept { return offset_; }
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
    [[nodiscard]] std::size_t remaining() const noexcept { return capacity_ - offset_; }

private:
    static constexpr std::size_t alignment_ = 16;
    std::byte*   memory_   = nullptr;
    std::size_t  capacity_ = 0;
    std::size_t  offset_   = 0;
};

// ---------------------------------------------------------------------------
// PoolAllocator – fixed-size blocks, O(1) alloc/free
// ---------------------------------------------------------------------------
template <typename T, std::size_t BlockCount>
class PoolAllocator {
public:
    static_assert(std::is_trivially_destructible_v<T> || std::is_nothrow_destructible_v<T>);

    PoolAllocator() {
        for (std::size_t i = 0; i < BlockCount - 1; ++i) {
            *reinterpret_cast<std::size_t*>(&storage_[i * sizeof(T)]) = i + 1;
        }
        *reinterpret_cast<std::size_t*>(&storage_[(BlockCount - 1) * sizeof(T)]) = static_cast<std::size_t>(-1);
        free_list_ = 0;
    }

    [[nodiscard]] T* allocate() noexcept {
        if (free_list_ == static_cast<std::size_t>(-1)) return nullptr;
        std::size_t idx = free_list_;
        free_list_ = *reinterpret_cast<std::size_t*>(&storage_[idx * sizeof(T)]);
        return reinterpret_cast<T*>(&storage_[idx * sizeof(T)]);
    }

    void deallocate(T* ptr) noexcept {
        if (!ptr) return;
        auto* base = reinterpret_cast<std::byte*>(&storage_[0]);
        auto* p    = reinterpret_cast<std::byte*>(ptr);
        std::size_t idx = static_cast<std::size_t>(p - base) / sizeof(T);
        *reinterpret_cast<std::size_t*>(ptr) = free_list_;
        free_list_ = idx;
    }

    template <typename... Args>
    T* create(Args&&... args) {
        T* mem = allocate();
        if (!mem) return nullptr;
        return new (mem) T(std::forward<Args>(args)...);
    }

    void destroy(T* ptr) {
        if (!ptr) return;
        ptr->~T();
        deallocate(ptr);
    }

private:
    alignas(T) std::byte storage_[BlockCount * sizeof(T)];
    std::size_t free_list_ = 0;
};

// ---------------------------------------------------------------------------
// RingAllocator – continuous overwrite, useful for streaming / frame history
// ---------------------------------------------------------------------------
class RingAllocator {
public:
    explicit RingAllocator(std::size_t capacity_bytes) {
        capacity_ = capacity_bytes;
        memory_   = static_cast<std::byte*>(
            ::operator new(capacity_, std::align_val_t{16}));
    }

    ~RingAllocator() {
        ::operator delete(memory_, std::align_val_t{16});
    }

    RingAllocator(const RingAllocator&) = delete;
    RingAllocator& operator=(const RingAllocator&) = delete;

    [[nodiscard]] void* allocate(std::size_t size, std::size_t alignment = 16) noexcept {
        std::size_t aligned = (head_ + (alignment - 1)) & ~(alignment - 1);
        if (aligned + size > capacity_) {
            // wrap
            aligned = 0;
            if (size > capacity_) return nullptr;
        }
        head_ = aligned + size;
        return memory_ + aligned;
    }

    void reset() noexcept { head_ = 0; }

private:
    std::byte*  memory_   = nullptr;
    std::size_t capacity_ = 0;
    std::size_t head_     = 0;
};

} // namespace engine::core
