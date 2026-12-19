// SPDX-License-Identifier: GPL-3.0-only
#include "order.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

template <class Predicate> void check(std::vector<int> items, Predicate history) {
    auto expected = items;
    std::stable_partition(expected.begin(), expected.end(), [&](int id) { return !history(id); });
    int expectedMoves = 0;
    bool sawHistory = false;
    for (int item : items) {
        if (history(item))
            sawHistory = true;
        else if (sawHistory)
            ++expectedMoves;
    }
    int n = static_cast<int>(items.size());
    std::vector<int> scratch(n + 2, -1);
    auto run = [&] { return reorder(items.data(), n, scratch.data() + 1, history); };
    if (run() != expectedMoves || items != expected || run() != 0 || items != expected ||
        scratch.front() != -1 || scratch.back() != -1) {
        std::cerr << "Queue ordering failed at length " << n << '\n';
        std::exit(1);
    }
}

int main() {
    // All possible interleavings through length 10, including empty and uniform.
    for (int n = 0; n <= 10; ++n) {
        std::vector<int> items(n);
        std::iota(items.begin(), items.end(), 0);
        for (int mask = 0; mask < (1 << n); ++mask)
            check(items, [mask](int i) { return (mask >> i) & 1; });
    }
    std::mt19937 rng(620);
    for (int n : {0, 1, 2, 64, 596, 750, 4096}) {
        std::vector<int> items(n);
        std::iota(items.begin(), items.end(), 0);
        for (int pass = 0; pass < 100; ++pass) {
            std::shuffle(items.begin(), items.end(), rng);
            check(items, [pass](int id) { return id % 100 <= pass; });
        }
    }
    std::cout << "2747 queue ordering tests passed\n";
}
