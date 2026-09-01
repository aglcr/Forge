#pragma once

#include "View2D.h"
#include "Allocator.h"
#include <cstddef>
#include <stdexcept>
#include <new>
#include <algorithm>

template<typename T>
class Array2D {
public:
    using value_type = T;

    Array2D() : data_(nullptr), rows_(0), cols_(0), maxRows_(0), allocator_(nullptr), marker_(0) {}

    // Allocates with fixed capacity. Initial row count is 0.
    Array2D(Allocator& allocator, size_t maxRows, size_t cols)
        : rows_(0), cols_(cols), maxRows_(maxRows), allocator_(&allocator) {

        marker_ = allocator_->getMarker();
        size_t totalElements = maxRows_ * cols_;
        data_ = static_cast<T*>(allocator_->alloc(sizeof(T) * totalElements, alignof(T)));

        if (!data_ && totalElements > 0) {
            throw std::bad_alloc();
        }
    }

    // Allocates and initializes default elements.
    Array2D(Allocator& allocator, size_t rows, size_t cols, size_t maxRows)
        : rows_(rows), cols_(cols), maxRows_(std::max(rows, maxRows)), allocator_(&allocator) {

        marker_ = allocator_->getMarker();
        size_t totalElements = maxRows_ * cols_;
        data_ = static_cast<T*>(allocator_->alloc(sizeof(T) * totalElements, alignof(T)));

        if (!data_ && totalElements > 0) {
            throw std::bad_alloc();
        }

        size_t activeElements = rows_ * cols_;
        for (size_t i = 0; i < activeElements; ++i) {
            new (&data_[i]) T();
        }
    }

    ~Array2D() {
        clear();
        if (data_ && allocator_) {
            allocator_->freeToMarker(marker_);
        }
    }

    // Disable copy
    Array2D(const Array2D& other) = delete;
    Array2D& operator=(const Array2D& other) = delete;

    // Move constructor
    Array2D(Array2D&& other) noexcept
        : data_(other.data_), rows_(other.rows_), cols_(other.cols_), maxRows_(other.maxRows_),
          allocator_(other.allocator_), marker_(other.marker_) {
        other.data_ = nullptr;
        other.rows_ = 0;
        other.cols_ = 0;
        other.maxRows_ = 0;
        other.allocator_ = nullptr;
    }

    // Move assignment
    Array2D& operator=(Array2D&& other) noexcept {
        if (this != &other) {
            clear();
            if (data_ && allocator_) {
                allocator_->freeToMarker(marker_);
            }
            data_ = other.data_;
            rows_ = other.rows_;
            cols_ = other.cols_;
            maxRows_ = other.maxRows_;
            allocator_ = other.allocator_;
            marker_ = other.marker_;
            other.data_ = nullptr;
            other.rows_ = 0;
            other.cols_ = 0;
            other.maxRows_ = 0;
            other.allocator_ = nullptr;
        }
        return *this;
    }

    /**
     * Adds a new row at the end.
     * Elements in the new row are default-constructed.
     */
    void pushRow() {
        if (rows_ >= maxRows_) {
            throw std::out_of_range("Array2D maxRows exceeded");
        }
        T* rowStart = &data_[rows_ * cols_];
        for (size_t i = 0; i < cols_; ++i) {
            new (&rowStart[i]) T();
        }
        rows_++;
    }

    void popRow() {
        if (rows_ > 0) {
            rows_--;
            T* rowStart = &data_[rows_ * cols_];
            for (size_t i = 0; i < cols_; ++i) {
                rowStart[i].~T();
            }
        }
    }

    void clear() {
        while (rows_ > 0) {
            popRow();
        }
    }

    // Indexing: array(row, col)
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
    [[nodiscard]] size_t maxRows() const { return maxRows_; }
    [[nodiscard]] size_t size() const { return rows_ * cols_; }
    [[nodiscard]] bool empty() const { return rows_ == 0; }

    T* data() { return data_; }
    const T* data() const { return data_; }

    View2D<T> view() { return View2D<T>(data_, rows_, cols_); }
    View2D<const T> view() const { return View2D<const T>(data_, rows_, cols_); }

    View2D<T> view(size_t startRow, size_t rowCount) {
        return View2D<T>(data_ + (startRow * cols_), rowCount, cols_);
    }
    View2D<const T> view(size_t startRow, size_t rowCount) const {
        return View2D<const T>(data_ + (startRow * cols_), rowCount, cols_);
    }

private:
    T* data_;
    size_t rows_;
    size_t cols_;
    size_t maxRows_;
    Allocator* allocator_;
    Allocator::Marker marker_;
};
