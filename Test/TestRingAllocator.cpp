#include <iostream>
#include <stdexcept>
#include <cstdlib>

#include "../Source/RingAllocator.h"
#include "../Source/Array1D.h"

using namespace std;

static bool all_ok_ring = true;

void expectRing(bool cond, const char* msg) {
	if (!cond) {
		cerr << "FAIL: " << msg << "\n";
		all_ok_ring = false;
	} else {
		cout << "OK: " << msg << "\n";
	}
}

int main() {
	// Create allocator with 1024 bytes (already a multiple of 256)
	RingAllocator ra(1024);

	// Base address should be 256-byte aligned
	expectRing(ra.get_base_address() % 256 == 0, "base address is 256-byte aligned");

	// Use Array1D which allocates via the allocator
	{
		Array1D<int> arr(ra, 4);
		arr.pushBack(1);
		arr.pushBack(2);
		arr.pushBack(3);
		arr.pushBack(4);

		expectRing(arr.size() == 4, "Array1D allocated 4 elements via RingAllocator");
		expectRing(arr[0] == 1 && arr[3] == 4, "Array1D stored values correctly");

		// pushing beyond capacity should throw
		bool threw = false;
		try { arr.pushBack(5); } catch (const std::out_of_range&) { threw = true; }
		expectRing(threw, "Array1D pushBack beyond capacity throws");

		ra.print_memory_map();
	}

	// After Array1D destructor, allocator may restore state depending on freeToMarker implementation.
	ra.print_memory_map();

	// Test move semantics with Array1D
	{
		Array1D<int> c(ra, 3);
		c.pushBack(9);
		c.pushBack(8);
		Array1D<int> d(std::move(c));
		expectRing(c.size() == 0 && d.size() == 2 && d[0] == 9, "Array1D move constructor transfers ownership using RingAllocator");
	}

	expectRing(true, "ring allocator basic lifecycle with Array1D completed");

	cout << (all_ok_ring ? "ALL RING ALLOCATOR TESTS PASSED\n" : "SOME RING ALLOCATOR TESTS FAILED\n");
	return all_ok_ring ? 0 : 1;
}
