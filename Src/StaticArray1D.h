#pragma once

#include "View1D.h"
#include <cstddef>
#include <stdexcept>
#include <initializer_list>
#include <utility>
#include <new>
#include <type_traits>

// A fixed-capacity Array1D that stores its elements inside the object (suitable for
// stack allocation). API mirrors Array1D where practical so it can be used
// interchangeably for most use-cases.
template<typename T, size_t N>
class StaticArray1D {
public:
	using value_type = T;
	using pointer = T*;
	using const_pointer = const T*;
	using reference = T&;
	using const_reference = const T&;
	using iterator = T*;
	using const_iterator = const T*;

	StaticArray1D() : size_(0) {}

	StaticArray1D(std::initializer_list<T> list) : size_(0) {
		if (list.size() > N) throw std::out_of_range("StaticArray1D initializer_list exceeds capacity");
		size_t i = 0;
		for (const auto& item : list) {
			new (&dataAt(i)) T(item);
			++i;
		}
		size_ = list.size();
	}

	~StaticArray1D() {
		clear();
	}

	// Disable copy to avoid accidental expensive copies. Enable move.
	StaticArray1D(const StaticArray1D& other) = delete;
	StaticArray1D& operator=(const StaticArray1D& other) = delete;

	StaticArray1D(StaticArray1D&& other) noexcept : size_(0) {
		// Move elements from other into this buffer
		for (size_t i = 0; i < other.size_; ++i) {
			new (&dataAt(i)) T(std::move(other.dataAt(i)));
			other.dataAt(i).~T();
		}
		size_ = other.size_;
		other.size_ = 0;
	}

	StaticArray1D& operator=(StaticArray1D&& other) noexcept {
		if (this != &other) {
			clear();
			for (size_t i = 0; i < other.size_; ++i) {
				new (&dataAt(i)) T(std::move(other.dataAt(i)));
				other.dataAt(i).~T();
			}
			size_ = other.size_;
			other.size_ = 0;
		}
		return *this;
	}

	void pushBack(const T& value) {
		if (size_ >= N) throw std::out_of_range("StaticArray1D capacity exceeded");
		new (&dataAt(size_)) T(value);
		++size_;
	}

	template<typename... Args>
	void emplaceBack(Args&&... args) {
		if (size_ >= N) throw std::out_of_range("StaticArray1D capacity exceeded");
		new (&dataAt(size_)) T(std::forward<Args>(args)...);
		++size_;
	}

	void popBack() {
		if (size_ > 0) {
			(--size_);
			dataAt(size_).~T();
		}
	}

	void clear() {
		while (size_ > 0) popBack();
	}

	void resizeMax() {
		// Does not value-initialize elements. Mirrors Array1D behavior.
		size_ = N;
	}

	void resizeMax(const T& value) {
		for (size_t i = 0; i < N; ++i) {
			// If already constructed leave it; otherwise construct with value.
			if (i >= size_) new (&dataAt(i)) T(value);
			else {
				dataAt(i).~T();
				new (&dataAt(i)) T(value);
			}
		}
		size_ = N;
	}

	void resize(size_t newSize) {
		if (newSize > N) throw std::out_of_range("StaticArray1D resize exceeds capacity");
		// Do not construct elements when enlarging; mirror Array1D behavior.
		// When shrinking, destroy trailing elements.
		while (size_ > newSize) popBack();
		size_ = newSize;
	}

	void resize(size_t newSize, const T& value) {
		if (newSize > N) throw std::out_of_range("StaticArray1D resize exceeds capacity");
		// Construct new elements with value
		for (size_t i = size_; i < newSize; ++i) new (&dataAt(i)) T(value);
		// Destroy if shrinking
		for (size_t i = newSize; i < size_; ++i) dataAt(i).~T();
		size_ = newSize;
	}

	T& operator[](size_t index) { return dataAt(index); }
	const T& operator[](size_t index) const { return dataAt(index); }

	T& at(size_t index) {
		if (index >= size_) throw std::out_of_range("StaticArray1D index out of range");
		return dataAt(index);
	}

	[[nodiscard]] size_t size() const { return size_; }
	[[nodiscard]] size_t capacity() const { return N; }
	[[nodiscard]] bool empty() const { return size_ == 0; }

	T* data() { return reinterpret_cast<T*>(storage_); }
	const T* data() const { return reinterpret_cast<const T*>(storage_); }

	T* begin() { return data(); }
	T* end() { return data() + size_; }
	const T* begin() const { return data(); }
	const T* end() const { return data() + size_; }

	View1D<T> view() { return View1D<T>(data(), size_); }
	View1D<const T> view() const { return View1D<const T>(data(), size_); }

	View1D<T> view(size_t start, size_t count) { return View1D<T>(data() + start, count); }
	View1D<const T> view(size_t start, size_t count) const { return View1D<const T>(data() + start, count); }

private:
	// Raw storage with proper alignment for T
	alignas(T) unsigned char storage_[sizeof(T) * N];
	size_t size_ = 0;

	// Access element at index as reference (assumes constructed)
	T& dataAt(size_t index) {
		return *reinterpret_cast<T*>(storage_ + index * sizeof(T));
	}
	const T& dataAt(size_t index) const {
		return *reinterpret_cast<const T*>(storage_ + index * sizeof(T));
	}
};
