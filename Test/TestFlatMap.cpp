#include <iostream>
#include <string>
#include <cassert>

#include "../Source/FlatMap.h"
#include "../Source/StackAllocator.h"

int main() {
	StackAllocator stack(4096);
	FlatMap<int, std::string> map(&stack, 8);

	auto res1 = map.insert_or_assign(10, "ten");
	if (!res1.first) { std::cerr << "Failed to insert key 10\n"; return 1; }

	auto p = map.try_get(10);
	if (!p) { std::cerr << "Failed to find key 10 after insert\n"; return 1; }
	if (*p != "ten") { std::cerr << "Value mismatch for key 10\n"; return 1; }

	// insert more keys
	map.insert_or_assign(5, "five");
	map.insert_or_assign(15, "fifteen");
	map.insert_or_assign(12, "twelve");

	// ensure ordering and lookup
	const std::string* pv = map.try_get(12);
	if (!pv || *pv != "twelve") { std::cerr << "Lookup failed for key 12\n"; return 1; }

	// erase a key
	if (!map.erase(10)) { std::cerr << "Erase failed for key 10\n"; return 1; }
	if (map.try_get(10) != nullptr) { std::cerr << "Key 10 still present after erase\n"; return 1; }

	// iterate and print
	std::cout << "Map contents:\n";
	for (auto it = map.begin(); it != map.end(); ++it) {
		std::cout << "  " << it->first << " -> " << it->second << "\n";
	}

	std::cout << "FlatMap tests passed\n";
	return 0;
}
