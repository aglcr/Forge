#pragma once

#include "Allocator.h"
#include <cstdint>
#include <cstddef>
#include <utility>
#include <new>
#include <cstdlib>

/**
 * A Circular Buffer Allocator (Ring Buffer).
 * Useful for temporary data with a rolling lifetime, such as per-frame data.
 * This implementation wraps the head back to the start when the remaining space is insufficient.
 * Note: It is the user's responsibility to ensure that data is no longer in use
 * before it is overwritten by the wrapping head.
 */
class CircularBufferAllocator : public Allocator {
public:
    explicit CircularBufferAllocator(size_t sizeBytes) : capacity(sizeBytes) {
        base = static_cast<uint8_t*>(std::malloc(sizeBytes));
        head = 0;
    }

    ~CircularBufferAllocator() override {
        std::free(base);
    }

    // Disable copying
    CircularBufferAllocator(const CircularBufferAllocator&) = delete;
    CircularBufferAllocator& operator=(const CircularBufferAllocator&) = delete;

    /**
     * Allocates a block of memory.
     * If the allocation would exceed the buffer's end, it wraps around to the beginning.
     */
    void* alloc(size_t sizeBytes, size_t alignment) override {
        if (sizeBytes == 0 || sizeBytes > capacity) return nullptr;

        // Calculate current position with alignment
        size_t currentAddr = reinterpret_cast<size_t>(base) + head;
        size_t misalignment = currentAddr % alignment;
        size_t adjustment = (misalignment == 0) ? 0 : (alignment - misalignment);

        // If it doesn't fit at the end, wrap to the beginning
        if (head + adjustment + sizeBytes > capacity) {
            head = 0;
            currentAddr = reinterpret_cast<size_t>(base);
            misalignment = currentAddr % alignment;
            adjustment = (misalignment == 0) ? 0 : (alignment - misalignment);

            // Check if it fits at the beginning
            if (adjustment + sizeBytes > capacity) {
                return nullptr;
            }
        }

        head += adjustment;
        void* ptr = base + head;
        head += sizeBytes;

        return ptr;
    }

    void dealloc(void* ptr) override {
        // Circular buffer doesn't support individual deallocations.
    }

    [[nodiscard]] Marker getMarker() const override { return head; }

    void freeToMarker(Marker marker) override {
        // For a circular buffer, we only allow rolling back if the marker is behind the current head.
        // This is a bit risky if we've wrapped around, but for the LIFO use case in Array1D it works.
        if (marker <= head) {
            head = marker;
        }
    }

    void clear() override {
        head = 0;
    }

    [[nodiscard]] size_t getHead() const { return head; }
    [[nodiscard]] size_t getTotalCapacity() const { return capacity; }

private:
    uint8_t* base = nullptr;
    size_t head = 0;
    size_t capacity = 0;
};
