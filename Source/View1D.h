#pragma once

#include <cstddef>

template<typename T>
class View1D {
public:
    using value_type = T;

    View1D() : data_(nullptr), size_(0) {}
    View1D(T* data, size_t size) : data_(data), size_(size) {}

    T& operator[](size_t index) { return data_[index]; }
    const T& operator[](size_t index) const { return data_[index]; }

    [[nodiscard]] size_t size() const { return size_; }
    [[nodiscard]] bool empty() const { return size_ == 0; }

    T* data() { return data_; }
    const T* data() const { return data_; }

    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

    View1D<T> view(size_t start, size_t count) const {
        return View1D<T>(data_ + start, count);
    }

private:
    T* data_;
    size_t size_;
};
