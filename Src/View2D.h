#pragma once

#include <cstddef>

template<typename T>
class View2D {
public:
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;

    View2D() : data_(nullptr), rows_(0), cols_(0) {}
    View2D(T* data, size_t rows, size_t cols) : data_(data), rows_(rows), cols_(cols) {}

    T& operator()(size_t row, size_t col) {
        return data_[row * cols_ + col];
    }

    const T& operator()(size_t row, size_t col) const {
        return data_[row * cols_ + col];
    }

    T* rowPtr(size_t row) {
        return &data_[row * cols_];
    }

    const T* rowPtr(size_t row) const {
        return &data_[row * cols_];
    }

    [[nodiscard]] size_t rows() const { return rows_; }
    [[nodiscard]] size_t cols() const { return cols_; }
    [[nodiscard]] size_t size() const { return rows_ * cols_; }

    T* data() { return data_; }
    const T* data() const { return data_; }

    View2D<T> view(size_t startRow, size_t rowCount) const {
        return View2D<T>(data_ + (startRow * cols_), rowCount, cols_);
    }

private:
    T* data_;
    size_t rows_;
    size_t cols_;
};
