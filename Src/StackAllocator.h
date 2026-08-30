#pragma once

#include "Allocator.h"
#include <cstdint>
#include <cstddef>
#include <utility>
#include <new>
#include <cstdlib>

class StackAllocator : public Allocator {
public:
    explicit StackAllocator(size_t sizeBytes) : capacity(sizeBytes) {
        base = static_cast<uint8_t*>(std::malloc(sizeBytes));
        top = 0;
    }

    ~StackAllocator() override {
        std::free(base);
    }

    // Disable copying
    StackAllocator(const StackAllocator&) = delete;
    StackAllocator& operator=(const StackAllocator&) = delete;

    void* alloc(size_t sizeBytes, size_t alignment) override {
        size_t currentAddr = reinterpret_cast<size_t>(base) + top;
        size_t misalignment = currentAddr % alignment;
        size_t adjustment = (misalignment == 0) ? 0 : (alignment - misalignment);

        if (top + adjustment + sizeBytes > capacity) {
            return nullptr;
        }

        top += adjustment;
        void* ptr = base + top;
        top += sizeBytes;

        return ptr;
    }

    template<typename T, typename... Args>
    T* allocNew(Args&&... args) {
        void* mem = alloc(sizeof(T), alignof(T));
        if (!mem) return nullptr;
        return new (mem) T(std::forward<Args>(args)...);
    }

    void dealloc(void* ptr) override {
        // Stack allocator doesn't support individual deallocations
        // unless it's the very last allocation, but for simplicity we keep it no-op.
    }

    [[nodiscard]] Marker getMarker() const override { return top; }

    void freeToMarker(Marker marker) override {
        if (marker <= top) {
            top = marker;
        }
    }

    void clear() override {
        top = 0;
    }

    [[nodiscard]] size_t getUsedMemory() const { return top; }
    [[nodiscard]] size_t getTotalCapacity() const { return capacity; }

private:
    uint8_t* base = nullptr;
    size_t top = 0;
    size_t capacity = 0;
};
