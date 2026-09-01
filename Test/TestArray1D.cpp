#include <iostream>
#include <stdexcept>
#include <cstdlib>

#include "../Source/Array1D.h"
#include "../Source/CircularBufferAllocator.h"
#include "../Source/StaticArray1D.h"

using namespace std;

static bool all_ok = true;

void expectTrue(bool cond, const char* msg) {
	if (!cond) {
		cerr << "FAIL: " << msg << "\n";
		all_ok = false;
	} else {
		cout << "OK: " << msg << "\n";
	}


}

int main() {
	CircularBufferAllocator alloc(1024);

	// Basic construction
	Array1D<int> a(alloc, 5);
	expectTrue(a.capacity() == 5, "capacity is 5 after construction");
	expectTrue(a.size() == 0, "size is 0 after construction");

	// pushBack and operator[]
	a.pushBack(1);
	a.pushBack(2);
	a.pushBack(3);
	expectTrue(a.size() == 3, "size is 3 after three pushBack calls");
	expectTrue(a[0] == 1 && a[1] == 2 && a[2] == 3, "values preserved after pushBack");

	// emplaceBack
	a.emplaceBack(4);
	a.emplaceBack(5);
	expectTrue(a.size() == 5, "size is 5 after emplaceBack to capacity");

	// pushing beyond capacity should throw
	bool threw = false;
	try {
		a.pushBack(6);
	} catch (const out_of_range&) {
		threw = true;
	}
	expectTrue(threw, "pushBack beyond capacity throws out_of_range");

	// view and resizeMax
	auto v = a.view();
	expectTrue(v.size() == a.size(), "view size matches array size");

	// popBack and clear
	a.popBack();
	expectTrue(a.size() == 4, "size decremented after popBack");
	a.clear();
	expectTrue(a.size() == 0 && a.empty(), "clear empties the array");

	// resize with value
	Array1D<int> b(alloc, 4);
	b.resize(4, 7);
	expectTrue(b.size() == 4 && b[0] == 7 && b[3] == 7, "resize with value constructs elements");

	// move semantics
	Array1D<int> c(alloc, 3);
	c.pushBack(9);
	c.pushBack(8);
	Array1D<int> d(std::move(c));
	expectTrue(c.size() == 0 && d.size() == 2 && d[0] == 9, "move constructor transfers ownership");

	// StaticArray1D tests moved to Tests/TestStaticArray1D.cpp

	cout << (all_ok ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
	return all_ok ? 0 : 1;
}
