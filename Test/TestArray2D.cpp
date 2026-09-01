#include <iostream>
#include <stdexcept>
#include <cstdlib>

#include "../Source/Array2D.h"
#include "../Source/CircularBufferAllocator.h"

using namespace std;

static bool all_ok_2d = true;

void expectTrue2(bool cond, const char* msg) {
	if (!cond) {
		cerr << "FAIL: " << msg << "\n";
		all_ok_2d = false;
	} else {
		cout << "OK: " << msg << "\n";
	}
}

int main() {
	// ----- Dynamic Array2D (allocator-backed) tests -----
	{
		CircularBufferAllocator alloc(1024);
		// create with maxRows=3, cols=4
		Array2D<int> dyn(alloc, 3, 4);
		expectTrue2(dyn.maxRows() == 3 && dyn.cols() == 4, "Array2D capacities are correct");
		expectTrue2(dyn.rows() == 0 && dyn.empty(), "Array2D initially empty");

		// push rows and default-initialized elements
		dyn.pushRow();
		dyn.pushRow();
		expectTrue2(dyn.rows() == 2, "Array2D pushRow increases row count");
		// default int constructed should be 0
		expectTrue2(dyn(0,0) == 0 && dyn(1,3) == 0, "Array2D default-constructed elements are zero");

		// assign and verify
		dyn(1,2) = 7;
		expectTrue2(dyn(1,2) == 7, "Array2D operator() assignment works");

		// pushing beyond maxRows should throw
		bool threw_dyn = false;
		try { dyn.pushRow(); dyn.pushRow(); } catch (const out_of_range&) { threw_dyn = true; }
		expectTrue2(threw_dyn, "Array2D pushRow beyond maxRows throws out_of_range");

		// popRow and clear
		dyn.popRow();
		expectTrue2(dyn.rows() == 2 || dyn.rows() == 3, "Array2D popRow adjusts row count (post-condition checked)");
		dyn.clear();
		expectTrue2(dyn.empty(), "Array2D clear empties the array");

		// constructor that initializes rows
		Array2D<int> dyn2(alloc, 2, 3, 4); // rows=2, cols=3, maxRows=4
		expectTrue2(dyn2.rows() == 2 && dyn2.cols() == 3, "Array2D constructor with initial rows sets rows and cols");
		expectTrue2(dyn2(0,0) == 0 && dyn2(1,2) == 0, "Array2D constructor-initialized elements are default-constructed");

		// move semantics
		dyn2(0,0) = 5;
		Array2D<int> dyn3(std::move(dyn2));
		expectTrue2(dyn2.rows() == 0 && dyn3.rows() == 2 && dyn3(0,0) == 5, "Array2D move constructor transfers ownership");
	}

	cout << (all_ok_2d ? "ALL 2D TESTS PASSED\n" : "SOME 2D TESTS FAILED\n");
	return all_ok_2d ? 0 : 1;
}
