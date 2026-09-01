#include <iostream>
#include <stdexcept>
#include <cstdlib>

#include "../Source/StaticArray1D.h"

using namespace std;

static bool all_ok_static1d = true;

void expectStatic1D(bool cond, const char* msg) {
	if (!cond) {
		cerr << "FAIL: " << msg << "\n";
		all_ok_static1d = false;
	} else {
		cout << "OK: " << msg << "\n";
	}
}

int main() {
	StaticArray1D<int, 4> s;
	expectStatic1D(s.capacity() == 4, "StaticArray1D capacity is 4");
	expectStatic1D(s.size() == 0, "StaticArray1D initially empty");

	s.pushBack(10);
	s.pushBack(11);
	expectStatic1D(s.size() == 2 && s[0] == 10 && s[1] == 11, "StaticArray1D pushBack and operator[]");

	s.emplaceBack(12);
	s.emplaceBack(13);
	expectStatic1D(s.size() == 4, "StaticArray1D emplaceBack up to capacity");

	bool threw_static = false;
	try {
		s.pushBack(14);
	} catch (const out_of_range&) {
		threw_static = true;
	}
	expectStatic1D(threw_static, "StaticArray1D pushBack beyond capacity throws");

	// initializer_list constructor
	StaticArray1D<int, 4> s2({1,2});
	expectStatic1D(s2.size() == 2 && s2[0] == 1 && s2[1] == 2, "StaticArray1D initializer_list constructs elements");

	// resize with value
	StaticArray1D<int, 4> s3;
	s3.resize(3, 5);
	expectStatic1D(s3.size() == 3 && s3[0] == 5 && s3[2] == 5, "StaticArray1D resize with value constructs elements");

	// move semantics
	StaticArray1D<int, 4> s4;
	s4.pushBack(7);
	s4.pushBack(8);
	StaticArray1D<int, 4> s5(std::move(s4));
	expectStatic1D(s4.size() == 0 && s5.size() == 2 && s5[0] == 7, "StaticArray1D move constructor transfers ownership");

	s3.clear();
	expectStatic1D(s3.empty(), "StaticArray1D clear empties the array");

	cout << (all_ok_static1d ? "ALL STATIC 1D TESTS PASSED\n" : "SOME STATIC 1D TESTS FAILED\n");
	return all_ok_static1d ? 0 : 1;
}
