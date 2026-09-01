#pragma once

#include "Allocator.h"
#include <algorithm>
#include <functional>
#include <utility>
#include <cassert>
#include <new>
#include <type_traits>

// A small flat_map implementation that stores elements in a contiguous
// array allocated from a provided Allocator. The map keeps elements
// ordered by key and uses binary search for lookups.

template<typename K, typename V, typename Compare = std::less<K>>
class FlatMap {
public:
	using key_type = K;
	using mapped_type = V;
	using value_type = std::pair<K, V>;
	using size_type = size_t;
	using iterator = value_type*;
	using const_iterator = const value_type*;

	explicit FlatMap(Allocator* allocator = nullptr, size_type reserveCapacity = 0)
		: alloc(allocator), data(nullptr), m_size(0), m_capacity(0) {
		if (reserveCapacity > 0 && alloc) reserve(reserveCapacity);
	}

	~FlatMap() {
		clear();
		if (data && alloc) {
			alloc->dealloc(data);
		}
	}

	FlatMap(const FlatMap&) = delete;
	FlatMap& operator=(const FlatMap&) = delete;

	FlatMap(FlatMap&& other) noexcept
		: alloc(other.alloc), data(other.data), m_size(other.m_size), m_capacity(other.m_capacity) {
		other.data = nullptr;
		other.m_size = 0;
		other.m_capacity = 0;
	}

	FlatMap& operator=(FlatMap&& other) noexcept {
		if (this != &other) {
			clear();
			if (data && alloc) alloc->dealloc(data);
			alloc = other.alloc;
			data = other.data;
			m_size = other.m_size;
			m_capacity = other.m_capacity;
			other.data = nullptr;
			other.m_size = 0;
			other.m_capacity = 0;
		}
		return *this;
	}

	void clear() {
		if (!data) return;
		for (size_type i = 0; i < m_size; ++i) {
			data[i].~value_type();
		}
		m_size = 0;
	}

	size_type size() const { return m_size; }
	bool empty() const { return m_size == 0; }

	iterator begin() { return data; }
	iterator end() { return data ? data + m_size : nullptr; }
	const_iterator begin() const { return data; }
	const_iterator end() const { return data ? data + m_size : nullptr; }

	const_iterator find(const K& key) const {
		if (!data) return nullptr;
		size_type lo = 0, hi = m_size;
		while (lo < hi) {
			size_type mid = (lo + hi) / 2;
			if (comp(data[mid].first, key)) {
				lo = mid + 1;
			} else if (comp(key, data[mid].first)) {
				hi = mid;
			} else {
				return &data[mid];
			}
		}
		return nullptr;
	}

	iterator find(const K& key) {
		return const_cast<iterator>(static_cast<const FlatMap*>(this)->find(key));
	}

	// insert or assign: if key exists, assign mapped value; otherwise insert
	std::pair<iterator, bool> insert_or_assign(const K& key, const V& value) {
		if (!alloc) return { nullptr, false };
		if (!data) reserve(4);

		// find insertion point
		size_type lo = 0, hi = m_size;
		while (lo < hi) {
			size_type mid = (lo + hi) / 2;
			if (comp(data[mid].first, key)) lo = mid + 1;
			else hi = mid;
		}

		if (lo < m_size && !comp(key, data[lo].first) && !comp(data[lo].first, key)) {
			// exists
			data[lo].second = value;
			return { &data[lo], false };
		}

		// need to insert at position lo
		if (m_size + 1 > m_capacity) {
			reserve(m_capacity ? m_capacity * 2 : 4);
		}

		// move elements to make room
		for (size_type i = m_size; i > lo; --i) {
			new (&data[i]) value_type(std::move(data[i - 1]));
			data[i - 1].~value_type();
		}

		new (&data[lo]) value_type(key, value);
		++m_size;
		return { &data[lo], true };
	}

	bool erase(const K& key) {
		iterator it = find(key);
		if (!it) return false;
		size_type idx = static_cast<size_type>(it - data);
		// destroy the element
		data[idx].~value_type();
		// shift remaining elements left
		for (size_type i = idx; i + 1 < m_size; ++i) {
			new (&data[i]) value_type(std::move(data[i + 1]));
			data[i + 1].~value_type();
		}
		--m_size;
		return true;
	}

	V* try_get(const K& key) {
		iterator it = find(key);
		return it ? &it->second : nullptr;
	}

	const V* try_get(const K& key) const {
		const_iterator it = find(key);
		return it ? &it->second : nullptr;
	}

	// Reserve capacity. Uses the allocator to obtain a new block and moves
	// existing elements into it. Returns true on success.
	bool reserve(size_type newCapacity) {
		if (!alloc) return false;
		if (newCapacity <= m_capacity) return true;

		size_t align = alignof(value_type);
		void* mem = alloc->alloc(sizeof(value_type) * newCapacity, align);
		if (!mem) return false;

		value_type* newBuf = static_cast<value_type*>(mem);

		// move-construct existing elements into new buffer
		for (size_type i = 0; i < m_size; ++i) {
			new (&newBuf[i]) value_type(std::move(data[i]));
			data[i].~value_type();
		}

		// free old buffer
		if (data) alloc->dealloc(data);

		data = newBuf;
		m_capacity = newCapacity;
		return true;
	}

private:
	Allocator* alloc;
	value_type* data;
	size_type m_size;
	size_type m_capacity;
	Compare comp;
};
