#include <iostream>
#include <stdexcept>
#include <cstdlib>

#include "../Source/StaticArray2D.h"

using namespace std;

static bool all_ok_static2d = true;

void expectStatic(bool cond, const char* msg) {
	if (!cond) {
		cerr << "FAIL: " << msg << "\n";
		all_ok_static2d = false;
	} else {
		cout << "OK: " << msg << "\n";
	}
}

int main() {
	// ----- StaticArray2D tests -----
	{
		StaticArray2D<int, 3, 4> m;
		expectStatic(m.maxRows() == 3 && m.maxCols() == 4, "StaticArray2D capacities are correct");
		expectStatic(m.rows() == 0 && m.cols() == 0, "StaticArray2D initially empty");

		m.resize(2, 3, 1);
		expectStatic(m.rows() == 2 && m.cols() == 3 && m(0,0) == 1 && m(1,2) == 1, "StaticArray2D resize with value populates elements");

		m.pushRow();
		expectStatic(m.rows() == 3, "StaticArray2D pushRow increases row count");

		bool threw2 = false;
		try { m.pushRow(); } catch (const out_of_range&) { threw2 = true; }
		expectStatic(threw2, "StaticArray2D pushRow beyond capacity throws");

		// modify and verify
		m(2,0) = 42;
		expectStatic(m(2,0) == 42, "StaticArray2D operator() assignment works");

		m.clear();
		expectStatic(m.empty(), "StaticArray2D clear empties the array");
	}

	cout << (all_ok_static2d ? "ALL STATIC 2D TESTS PASSED\n" : "SOME STATIC 2D TESTS FAILED\n");
	return all_ok_static2d ? 0 : 1;
}
