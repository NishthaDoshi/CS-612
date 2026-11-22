#include "lists.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)

template <class L>
void run(const char* name) {
    L list;
    const int T = 8, N = 2000;
    std::vector<std::thread> ts;

    // 1. disjoint inserts
    for (int t = 0; t < T; t++)
        ts.emplace_back([&, t] {
            for (int i = 0; i < N; i++) CHECK(list.insert(t * N + i + 1));
        });
    for (auto& th : ts) th.join();
    ts.clear();
    for (int k = 1; k <= T * N; k++) CHECK(list.find(k));

    // 2. disjoint removes, then list must be empty
    for (int t = 0; t < T; t++)
        ts.emplace_back([&, t] {
            for (int i = 0; i < N; i++) CHECK(list.remove(t * N + i + 1));
        });
    for (auto& th : ts) th.join();
    ts.clear();
    for (int k = 1; k <= T * N; k++) CHECK(!list.find(k));

    // 3. same-key race: exactly one insert wins, exactly one remove wins
    std::atomic<int> wins(0);
    for (int t = 0; t < T; t++)
        ts.emplace_back([&] { if (list.insert(500000)) wins++; });
    for (auto& th : ts) th.join();
    ts.clear();
    CHECK(wins == 1);

    wins = 0;
    for (int t = 0; t < T; t++)
        ts.emplace_back([&] { if (list.remove(500000)) wins++; });
    for (auto& th : ts) th.join();
    CHECK(wins == 1);

    printf("%s: PASS\n", name);
}

int main() {
    run<GlobalLockList>("global");
    run<HandOverHandList>("hand-over-hand");
}