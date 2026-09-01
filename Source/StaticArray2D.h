#pragma once

#include "View2D.h"
#include <cstddef>
#include <stdexcept>
#include <initializer_list>
#include <utility>
#include <new>

// Fixed-capacity 2D array stored inside the object (stack-friendly).
template<typename T, size_t R, size_t C>
class StaticArray2D {
public:
	using value_type = T;

	StaticArray2D() : rows_(0), cols_(0) {}

	// Disable copy
	StaticArray2D(const StaticArray2D& other) = delete;
	StaticArray2D& operator=(const StaticArray2D& other) = delete;

	// Move
	StaticArray2D(StaticArray2D&& other) noexcept : rows_(0), cols_(0) {
		for (size_t r = 0; r < other.rows_; ++r) {
			for (size_t c = 0; c < other.cols_; ++c) {
				new (&dataAt(r, c)) T(std::move(other.dataAt(r, c)));
				other.dataAt(r, c).~T();
			}
		}
		rows_ = other.rows_;
		cols_ = other.cols_;
		other.rows_ = 0;
		other.cols_ = 0;
	}

	StaticArray2D& operator=(StaticArray2D&& other) noexcept {
		if (this != &other) {
			clear();
			for (size_t r = 0; r < other.rows_; ++r) {
				for (size_t c = 0; c < other.cols_; ++c) {
					new (&dataAt(r, c)) T(std::move(other.dataAt(r, c)));
					other.dataAt(r, c).~T();
				}
			}
			rows_ = other.rows_;
			cols_ = other.cols_;
			other.rows_ = 0;
			other.cols_ = 0;
		}
		return *this;
	}

	~StaticArray2D() { clear(); }

	void pushRow() {
		if (rows_ >= R) throw std::out_of_range("StaticArray2D max rows exceeded");
		// If cols_ is zero, default to full capacity for new rows
		size_t colsToInit = cols_ == 0 ? C : cols_;
		for (size_t c = 0; c < colsToInit; ++c) {
			new (&dataAt(rows_, c)) T();
		}
		if (cols_ == 0) cols_ = colsToInit;
		rows_++;
	}

	void popRow() {
		if (rows_ > 0) {
			rows_--;
			for (size_t c = 0; c < cols_; ++c) {
				dataAt(rows_, c).~T();
			}
			if (rows_ == 0) cols_ = 0;
		}
	}

	void clear() {
		while (rows_ > 0) popRow();
	}

	void resize(size_t newRows, size_t newCols) {
		if (newRows > R || newCols > C) throw std::out_of_range("StaticArray2D resize exceeds capacity");
		// destroy extra rows
		while (rows_ > newRows) popRow();
		// construct new rows
		for (size_t r = rows_; r < newRows; ++r) {
			for (size_t c = 0; c < newCols; ++c) new (&dataAt(r, c)) T();
		}
		rows_ = newRows;
		cols_ = newCols;
	}

	void resize(size_t newRows, size_t newCols, const T& value) {
		if (newRows > R || newCols > C) throw std::out_of_range("StaticArray2D resize exceeds capacity");
		// destroy extra rows
		while (rows_ > newRows) popRow();
		// construct/assign elements
		for (size_t r = 0; r < newRows; ++r) {
			for (size_t c = 0; c < newCols; ++c) {
				if (r < rows_ && c < cols_) {
					dataAt(r, c).~T();
				}
				new (&dataAt(r, c)) T(value);
			}
		}
		rows_ = newRows;
		cols_ = newCols;
	}

	T& operator()(size_t r, size_t c) { return dataAt(r, c); }
	const T& operator()(size_t r, size_t c) const { return dataAt(r, c); }

	T* rowPtr(size_t r) { return reinterpret_cast<T*>(storage_) + (r * C); }
	const T* rowPtr(size_t r) const { return reinterpret_cast<const T*>(storage_) + (r * C); }

	[[nodiscard]] size_t rows() const { return rows_; }
	[[nodiscard]] size_t cols() const { return cols_; }
	[[nodiscard]] size_t maxRows() const { return R; }
	[[nodiscard]] size_t maxCols() const { return C; }
	[[nodiscard]] size_t size() const { return rows_ * cols_; }
	[[nodiscard]] bool empty() const { return rows_ == 0; }

	T* data() { return reinterpret_cast<T*>(storage_); }
	const T* data() const { return reinterpret_cast<const T*>(storage_); }

	View2D<T> view() { return View2D<T>(data(), rows_, cols_); }
	View2D<const T> view() const { return View2D<const T>(data(), rows_, cols_); }

private:
	alignas(T) unsigned char storage_[sizeof(T) * R * C];
	size_t rows_ = 0;
	size_t cols_ = 0; // active column count (<= C)

	T& dataAt(size_t r, size_t c) {
		return *reinterpret_cast<T*>(storage_ + (r * C + c) * sizeof(T));
	}
	const T& dataAt(size_t r, size_t c) const {
		return *reinterpret_cast<const T*>(storage_ + (r * C + c) * sizeof(T));
	}
};
