#pragma once

#include "Allocator.h"
#include <cstdint>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <algorithm>

/**
 * The "Dense Pool" (Slot Map) - The most powerful cache-optimized pool.
 *
 * Performance:
 * - Iteration: O(1) per element, perfectly contiguous (Maximum Cache Locality).
 * - Allocation: O(1) via handle recycling and linear dense growth.
 * - Deallocation: O(1) - Swaps with the last element to maintain density.
 *
 * Stability:
 * - Provides stable 'Handles' so you can reference objects even as they
 *   move in the dense array to maintain cache density.
 */
class PoolAllocator : public Allocator {
public:
    // A stable reference to an object in the pool
    struct Handle {
        uint32_t index;
        uint32_t generation;

        bool isValid() const { return index != 0xFFFFFFFF; }
        static Handle invalid() { return {0xFFFFFFFF, 0}; }
        bool operator==(const Handle& other) const {
            return index == other.index && generation == other.generation;
        }
    };

    PoolAllocator(size_t objectSize, size_t objectCount, size_t alignment = 64)
        : objectCount(objectCount), alignment(alignment) {

        // Ensure object size is aligned to cache lines or requested alignment
        this->objectSize = (objectSize + alignment - 1) & ~(alignment - 1);
        capacity = this->objectSize * objectCount;

        // Aligned allocation for the data buffer
        void* raw = std::malloc(capacity + alignment);
        data = static_cast<uint8_t*>(raw);
        alignedData = reinterpret_cast<uint8_t*>((reinterpret_cast<size_t>(data) + alignment - 1) & ~(alignment - 1));

        // Metadata arrays
        denseToSparse = static_cast<uint32_t*>(std::malloc(objectCount * sizeof(uint32_t)));
        sparseToDense = static_cast<uint32_t*>(std::malloc(objectCount * sizeof(uint32_t)));
        generations = static_cast<uint32_t*>(std::malloc(objectCount * sizeof(uint32_t)));
        freeSparseIndices = static_cast<uint32_t*>(std::malloc(objectCount * sizeof(uint32_t)));

        clear();
    }

    ~PoolAllocator() override {
        std::free(data);
        std::free(denseToSparse);
        std::free(sparseToDense);
        std::free(generations);
        std::free(freeSparseIndices);
    }

    // Disable copying
    PoolAllocator(const PoolAllocator&) = delete;
    PoolAllocator& operator=(const PoolAllocator&) = delete;

    /**
     * Allocates a new slot and returns a Pointer.
     * Note: The pointer is UNSTABLE and will change if other objects are deallocated.
     * For long-term storage, use the Handle system.
     */
    void* alloc(size_t sizeBytes, size_t /*alignment*/) override {
        if (sizeBytes > objectSize || usedCount >= objectCount) return nullptr;

        // 1. Get a free sparse index (Handle ID)
        uint32_t sIndex = freeSparseIndices[--freeStackTop];

        // 2. Map Sparse <-> Dense
        uint32_t dIndex = (uint32_t)usedCount++;
        sparseToDense[sIndex] = dIndex;
        denseToSparse[dIndex] = sIndex;

        // 3. Update generation for safety
        generations[sIndex]++;

        return alignedData + (dIndex * objectSize);
    }

    /**
     * Deallocates by pointer. Performs a swap-to-back to maintain contiguous memory.
     * Warning: This moves the last element in the dense array to the hole.
     */
    void dealloc(void* ptr) override {
        if (!ptr || usedCount == 0) return;

        // 1. Calculate dense index from pointer
        size_t offset = static_cast<uint8_t*>(ptr) - alignedData;
        uint32_t dIndex = static_cast<uint32_t>(offset / objectSize);

        // 2. Identify the sparse index (Handle) linked to this slot
        uint32_t sIndex = denseToSparse[dIndex];

        // 3. Swap the last active element into this hole to maintain density
        uint32_t lastDIndex = (uint32_t)--usedCount;
        if (dIndex != lastDIndex) {
            // Memory Swap
            std::memcpy(alignedData + (dIndex * objectSize), alignedData + (lastDIndex * objectSize), objectSize);

            // Update the mapping for the object that just moved
            uint32_t movedSIndex = denseToSparse[lastDIndex];
            sparseToDense[movedSIndex] = dIndex;
            denseToSparse[dIndex] = movedSIndex;
        }

        // 4. Return the sparse index to the free pool
        freeSparseIndices[freeStackTop++] = sIndex;
    }

    /**
     * Stable resolution: Returns the current pointer for a handle.
     */
    void* resolve(Handle h) const {
        if (h.index >= objectCount || generations[h.index] != h.generation) return nullptr;
        uint32_t dIndex = sparseToDense[h.index];
        return alignedData + (dIndex * objectSize);
    }

    /**
     * Gets a handle for a raw pointer.
     */
    Handle getHandle(void* ptr) const {
        size_t offset = static_cast<uint8_t*>(ptr) - alignedData;
        uint32_t dIndex = static_cast<uint32_t>(offset / objectSize);
        uint32_t sIndex = denseToSparse[dIndex];
        return { sIndex, generations[sIndex] };
    }

    /**
     * Returns a pointer to the start of the contiguous array of objects.
     * Use this for 100% cache-efficient iteration from 0 to getUsedCount().
     */
    template<typename T>
    T* getDenseBase() { return reinterpret_cast<T*>(alignedData); }

    void clear() override {
        usedCount = 0;
        freeStackTop = (uint32_t)objectCount;
        for (uint32_t i = 0; i < objectCount; ++i) {
            freeSparseIndices[i] = (uint32_t)((objectCount - 1) - i);
            generations[i] = 0;
            sparseToDense[i] = 0xFFFFFFFF;
        }
    }

    [[nodiscard]] Marker getMarker() const override { return usedCount; }
    void freeToMarker(Marker /*marker*/) override { /* Not supported for Dense Pools */ }
    [[nodiscard]] size_t getTotalCapacity() const override { return capacity; }
    [[nodiscard]] size_t getUsedCount() const { return usedCount; }

private:
    uint8_t* data = nullptr;        // Raw buffer
    uint8_t* alignedData = nullptr; // Aligned start of objects

    uint32_t* denseToSparse = nullptr; // Maps: Dense Index -> Sparse Index
    uint32_t* sparseToDense = nullptr; // Maps: Sparse Index -> Dense Index
    uint32_t* generations = nullptr;   // Generation counter for Handles
    uint32_t* freeSparseIndices = nullptr; // Stack of available Handle IDs

    size_t objectSize = 0;
    size_t objectCount = 0;
    size_t alignment = 0;
    size_t capacity = 0;
    size_t usedCount = 0;
    uint32_t freeStackTop = 0;
};
