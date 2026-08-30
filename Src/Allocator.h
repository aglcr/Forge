#pragma once

#include <cstddef>
#include <utility>
#include <new>

/**
 * Base class for all memory allocators.
 * Provides a common interface for different allocation strategies.
 */
class Allocator {
public:
    using Marker = size_t;

    virtual ~Allocator() = default;

    /**
     * Allocates a block of memory.
     * @param sizeBytes Number of bytes to allocate.
     * @param alignment Memory alignment (must be a power of two).
     * @return Pointer to the allocated memory, or nullptr if allocation fails.
     */
    virtual void* alloc(size_t sizeBytes, size_t alignment = 8) = 0;

    /**
     * Deallocates a block of memory.
     * @param ptr Pointer to the memory to deallocate.
     */
    virtual void dealloc(void* ptr) = 0;

    /**
     * Gets a marker representing the current state of the allocator.
     */
    [[nodiscard]] virtual Marker getMarker() const = 0;

    /**
     * Resets the allocator to a previously saved marker.
     */
    virtual void freeToMarker(Marker marker) = 0;

    /**
     * Resets the entire allocator.
     */
    virtual void clear() = 0;

    /**
     * Returns the total capacity of the allocator in bytes.
     */
    [[nodiscard]] virtual size_t getTotalCapacity() const = 0;

    /**
     * Helper to allocate and construct a new object.
     * @tparam T Type of object to construct.
     * @tparam Args Constructor argument types.
     * @param args Constructor arguments.
     * @return Pointer to the constructed object, or nullptr if allocation fails.
     */
    template<typename T, typename... Args>
    T* allocNew(Args&&... args) {
        void* mem = alloc(sizeof(T), alignof(T));
        if (!mem) return nullptr;
        return new (mem) T(std::forward<Args>(args)...);
    }

    /**
     * Helper to destruct and deallocate an object.
     * @tparam T Type of object.
     * @param ptr Pointer to the object.
     */
    template<typename T>
    void freeDelete(T* ptr) {
        if (ptr) {
            ptr->~T();
            dealloc(ptr);
        }
    }
};
