#pragma once

#include "Allocator.h"
#include <iostream>
#include <cstdint>
#include <vector>
#include <iomanip>
#include <malloc.h> // Required for _aligned_malloc and _aligned_free on Windows

struct Header {
    void* ptr;
    size_t size;
    size_t offset;
    bool empty;
};

// RingAllocator now implements the Allocator interface so it can be used
// polymorphically wherever Allocator* is accepted.
class RingAllocator : public Allocator {
private:
    uint8_t* memory;
    size_t total_capacity;
    std::vector<Header> blocks;
    size_t current_search_idx;

public:
    explicit RingAllocator(size_t sizeBytes) {
        // 1. Align total capacity to 256 bytes
        total_capacity = (sizeBytes + 255) & ~static_cast<size_t>(255);

        // 2. Allocate base memory at a 256-byte boundary using Windows specific allocator
        // Note: _aligned_malloc takes (size, alignment)
        memory = static_cast<uint8_t*>(_aligned_malloc(total_capacity, 256));
        if (!memory) throw std::bad_alloc();

        blocks.push_back({ memory, total_capacity, 0, true });
        current_search_idx = 0;
    }

    ~RingAllocator() override {
        // Must use _aligned_free to free memory allocated by _aligned_malloc
        _aligned_free(memory);
    }

    // Allocator interface
    void* alloc(size_t sizeBytes, size_t alignment = 256) override {
        if (sizeBytes == 0) return nullptr;

        // Use at least 256-byte alignment internally to match previous behaviour
        size_t align = std::max(alignment, static_cast<size_t>(256));

        // Align requested size up to 256 bytes as before
        size_t requested_size = (sizeBytes + 255) & ~static_cast<size_t>(255);

        size_t start_idx = current_search_idx;
        bool wrapped = false;

        while (true) {
            if (blocks[current_search_idx].empty && blocks[current_search_idx].size >= requested_size) {

                // Block is larger than needed -> split it
                if (blocks[current_search_idx].size > requested_size) {
                    size_t remaining_size = blocks[current_search_idx].size - requested_size;
                    size_t current_offset = blocks[current_search_idx].offset;

                    blocks[current_search_idx].size = requested_size;
                    blocks[current_search_idx].empty = false;

                    Header free_block = {
                        memory + current_offset + requested_size,
                        remaining_size,
                        current_offset + requested_size,
                        true
                    };

                    blocks.insert(blocks.begin() + current_search_idx + 1, free_block);
                }
                else {
                    // Exact size match -> just flip the flag
                    blocks[current_search_idx].empty = false;
                }

                void* user_ptr = blocks[current_search_idx].ptr;

                // Move search index forward (Circular Next-Fit)
                current_search_idx++;
                if (current_search_idx >= blocks.size()) {
                    current_search_idx = 0;
                }

                return user_ptr;
            }

            current_search_idx++;

            if (current_search_idx >= blocks.size()) {
                current_search_idx = 0;
                wrapped = true;
            }

            // Memory is full
            if (wrapped && current_search_idx == start_idx) {
                return nullptr;
            }
        }
    }

    void dealloc(void* p) override {
        if (!p) return;

        for (size_t i = 0; i < blocks.size(); ++i) {
            if (blocks[i].ptr == p) {
                blocks[i].empty = true;

                // Coalesce with NEXT block
                if (i + 1 < blocks.size() && blocks[i + 1].empty) {
                    if (current_search_idx == i + 1) current_search_idx = i;
                    else if (current_search_idx > i + 1) current_search_idx--;

                    blocks[i].size += blocks[i + 1].size;
                    blocks.erase(blocks.begin() + i + 1);
                }

                // Coalesce with PREVIOUS block
                if (i > 0 && blocks[i - 1].empty) {
                    if (current_search_idx == i) current_search_idx = i - 1;
                    else if (current_search_idx > i) current_search_idx--;

                    blocks[i - 1].size += blocks[i].size;
                    blocks.erase(blocks.begin() + i);
                }
                break;
            }
        }
    }

    // Helper to visualize the memory layout during testing
    void print_memory_map() {
        std::cout << "--- Memory Map (Total: " << total_capacity << " bytes) ---\n";
        for (size_t i = 0; i < blocks.size(); ++i) {
            std::cout << "Block " << i
                << " | Offset: " << std::setw(4) << blocks[i].offset
                << " | Size: " << std::setw(4) << blocks[i].size
                << " | " << (blocks[i].empty ? "[ FREE ]" : "[ USED ]")
                << (i == current_search_idx ? " <--- Search Start" : "") << "\n";
        }
        std::cout << "------------------------------------------\n\n";
    }

    // Expose base pointer for alignment testing
    uintptr_t get_base_address() const {
        return reinterpret_cast<uintptr_t>(memory);
    }

    [[nodiscard]] Marker getMarker() const override {
        return static_cast<Marker>(current_search_idx);
    }

    void freeToMarker(Marker marker) override {
        if (marker < blocks.size()) current_search_idx = static_cast<size_t>(marker);
    }

    void clear() override {
        blocks.clear();
        blocks.push_back({ memory, total_capacity, 0, true });
        current_search_idx = 0;
    }

    [[nodiscard]] size_t getTotalCapacity() const override { return total_capacity; }
};