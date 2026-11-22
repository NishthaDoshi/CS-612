#include "lists.hpp"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <thread>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 6) {
        printf("usage: %s <global|hoh> <threads> <seconds> <keyrange> <update%%>\n", argv[0]);
        return 1;
    }
    std::string type = argv[1];
    int nthreads = atoi(argv[2]);
    double secs  = atof(argv[3]);
    int range    = atoi(argv[4]);
    int upd      = atoi(argv[5]);

    ListBase* list = (type == "global") ? (ListBase*)new GlobalLockList()
                                        : (ListBase*)new HandOverHandList();

    // prefill with half the keys so the list has a steady size (~range/2)
    for (int k = 0; k < range; k += 2) list->insert(k + 1);

    std::atomic<bool> go(false), stop(false);
    std::vector<long> counts(nthreads * 16, 0);   // spaced out to avoid false sharing
    std::vector<std::thread> ts;

    for (int t = 0; t < nthreads; t++) {
        ts.emplace_back([&, t] {
            std::mt19937 rng(12345 + t);
            std::uniform_int_distribution<int> keyd(1, range);
            std::uniform_int_distribution<int> pct(0, 99);
            while (!go.load()) {}                 // wait for the start signal
            long ops = 0;
            while (!stop.load(std::memory_order_relaxed)) {
                int k = keyd(rng);
                int p = pct(rng);
                if (p < upd / 2)      list->insert(k);
                else if (p < upd)     list->remove(k);
                else                  list->find(k);
                ops++;
            }
            counts[t * 16] = ops;
        });
    }

    auto t0 = std::chrono::steady_clock::now();
    go = true;
    std::this_thread::sleep_for(std::chrono::duration<double>(secs));
    stop = true;
    for (auto& th : ts) th.join();
    double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    long total = 0;
    for (int t = 0; t < nthreads; t++) total += counts[t * 16];
    printf("%s,%d,%.0f\n", type.c_str(), nthreads, total / elapsed);   // CSV: type,threads,ops/sec
    return 0;
}