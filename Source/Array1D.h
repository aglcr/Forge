#pragma once

#include "View1D.h"
#include "Allocator.h"
#include <cstddef>
#include <stdexcept>
#include <initializer_list>
#include <algorithm>
#include <new>

template<typename T>
class Array1D {
public:
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using iterator = T*;
    using const_iterator = const T*;

    Array1D() : data_(nullptr), size_(0), capacity_(0), allocator_(nullptr), marker_(0) {}

    // Allocates with a fixed capacity. Initial size is 0.
    Array1D(Allocator& allocator, size_t capacity)
        : size_(0), capacity_(capacity), allocator_(&allocator) {
        marker_ = allocator_->getMarker();
        data_ = static_cast<T*>(allocator_->alloc(sizeof(T) * capacity_, alignof(T)));
        if (!data_ && capacity_ > 0) {
            throw std::bad_alloc();
        }
    }

    Array1D(Allocator& allocator, std::initializer_list<T> list)
        : size_(list.size()), capacity_(list.size()), allocator_(&allocator) {
        marker_ = allocator_->getMarker();
        data_ = static_cast<T*>(allocator_->alloc(sizeof(T) * capacity_, alignof(T)));
        if (!data_ && capacity_ > 0) {
            throw std::bad_alloc();
        }
        size_t i = 0;
        for (const auto& item : list) {
            new (&data_[i++]) T(item);
        }
    }

    ~Array1D() {
        clear();
        if (data_ && allocator_) {
            allocator_->freeToMarker(marker_);
        }
    }

    // Disable copy
    Array1D(const Array1D& other) = delete;
    Array1D& operator=(const Array1D& other) = delete;

    // Move constructor
    Array1D(Array1D&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_),
          allocator_(other.allocator_), marker_(other.marker_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        other.allocator_ = nullptr;
    }

    // Move assignment
    Array1D& operator=(Array1D&& other) noexcept {
        if (this != &other) {
            clear();
            if (data_ && allocator_) {
                allocator_->freeToMarker(marker_);
            }
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            allocator_ = other.allocator_;
            marker_ = other.marker_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
            other.allocator_ = nullptr;
        }
        return *this;
    }

    void pushBack(const T& value) {
        if (size_ >= capacity_) {
            throw std::out_of_range("Array1D capacity exceeded");
        }
        new (&data_[size_++]) T(value);
    }

    template<typename... Args>
    void emplaceBack(Args&&... args) {
        if (size_ >= capacity_) {
            throw std::out_of_range("Array1D capacity exceeded");
        }
        new (&data_[size_++]) T(std::forward<Args>(args)...);
    }

    void popBack() {
        if (size_ > 0) {
            data_[--size_].~T();
        }
    }

    void clear() {
        while (size_ > 0) {
            popBack();
        }
    }

    void resizeMax() {
        size_ = capacity_;
    }

    void resizeMax(const T& value) {
        size_ = capacity_;
        for(int i = 0; i < capacity_; i++)
            new (&data_[i]) T(value);
    }

    void resize(size_t newSize) {
        if (newSize > capacity_) {
            throw std::out_of_range("Array1D resize exceeds capacity");
        }
        size_ = newSize;
    }

    void resize(size_t newSize, const T& value) {
        if (newSize > capacity_) {
            throw std::out_of_range("Array1D resize exceeds capacity");
        }
        size_ = newSize;

        for(int i = 0; i < newSize; i++)
            new (&data_[i]) T(value);
    }

    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    T& at(size_t index) {
        if (index >= size_) throw std::out_of_range("Array1D index out of range");
        return data_[index];
    }

    [[nodiscard]] size_t size() const { return size_; }
    [[nodiscard]] size_t capacity() const { return capacity_; }
    [[nodiscard]] bool empty() const { return size_ == 0; }

    T* data() { return data_; }
    const T* data() const { return data_; }

    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

    View1D<T> view() { return View1D<T>(data_, size_); }
    View1D<const T> view() const { return View1D<const T>(data_, size_); }

    View1D<T> view(size_t start, size_t count) { return View1D<T>(data_ + start, count); }
    View1D<const T> view(size_t start, size_t count) const { return View1D<const T>(data_ + start, count); }

private:
    T* data_;
    size_t size_;
    size_t capacity_;
    Allocator* allocator_;
    Allocator::Marker marker_;
};
