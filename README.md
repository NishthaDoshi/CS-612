# CS 612: Computer Systems

Coursework for **CS 612: Computer Systems** at the Indian Institute of Technology Gandhinagar (Semester [Monsoon 2026]). Most assignments are adapted from the CS:APP labs by R. E. Bryant and D. R. O'Hallaron (Carnegie Mellon University).

**Author:** Nishtha Doshi

## Contents

| # | Assignment | Language | Folder |
|---|------------|----------|--------|
| 0 | Sorted doubly linked list with strict memory safety | C | [`A0-Memory-Safe-Linkedlist/`](A0-Memory-Safe-Linkedlist) |
| 1 | Data Lab: bit-level integer puzzles | C | [`A1-Data-lab/`](A1-Data-lab) |
| 2 | Bomb Lab: reverse engineering an x86-64 binary | x86-64 / gdb | [`A2-Bomb-lab/`](A2-Bomb-lab) |
| 3 | Cache Lab: cache simulator and cache-friendly transpose | C | [`A3-Cache-lab/`](A3-Cache-lab) |
| 4 | Dynamic memory allocation | C | [`A4-Dynamic-memory-allocation/`](A4-Dynamic-memory-allocation) |
| 5 | Concurrent linked lists: global lock vs hand-over-hand | C++ | [`A5-Concurrent-lists/`](A5-Concurrent-lists) |

---

## Assignment 0: Sorted doubly linked list

A sorted, doubly linked list of strings in C with ten operations (`list_new`, `list_insert`, `list_remove_head/tail/all`, `list_dedup`, `list_find`, `list_merge`, and others).

- Keeps six pointer invariants true after every call (size, head/tail consistency, `prev`/`next` symmetry, `strcmp` ordering, owned string copies).
- Handles `NULL` arguments and **allocation failure** cleanly: if the string copy fails after the node was allocated, the node is released and the list is left unchanged.
- `list_merge` relinks existing nodes with no allocation; `list_size` is O(1).
- Tested with AddressSanitizer and UBSan, including traces where `malloc` fails at random. **ASan reported zero leaks.**

**What I learnt:** how to keep every invariant true on every path (empty list, one element, head, tail) and how to clean up on allocation failure.

## Assignment 1: Data Lab

Eighteen puzzles implemented using only bitwise and limited arithmetic operators under strict operator-count limits (e.g. `bitCount`, `howManyBits`, `isLessOrEqual`, `logicalShift`, saturating add).

**What I learnt:** how to think in two's complement instead of ordinary arithmetic. Masks built by shifting small constants, the sign bit turned into an all-0s/all-1s mask (used for `conditional` and `satAdd`), `~x + 1` as negation, overflow detection from sign bits, divide-and-conquer bit counting, and binary search for the highest set bit in `howManyBits`.

## Assignment 2: Bomb Lab

Defused a six-phase binary bomb using only disassembly (`objdump`, `gdb`), with no source code.

- Phases covered string comparison, loops and condition codes, `switch` jump tables, fall-through with loops, `cmov`, and indexed array access.
- Only my write-up of the process is included here, not the answers.

**What I learnt:** how to disassemble a binary and read what the assembly actually does: translating `cmp`/`jXX` pairs back into C conditions, recognising loops, jump tables and `cmov`, and tracing arguments through registers and the stack.

## Assignment 3: Cache Lab

**Part A.** A cache simulator (`csim`) that models a write-back, write-allocate cache with LRU replacement, for any `s`, `E`, `b`. It reports hits, misses, evictions, and dirty bytes, and matches the reference simulator on the graded traces.

**Part B.** A matrix transpose tuned for a 1 KB direct-mapped cache (32 sets, 32-byte blocks). The final version reads 8 rows of A into local variables per column and writes them to one aligned block of B.

| Size | Simple transpose misses | 8x8 blocking | 4-row stripes | Final (8-row stripes) |
|------|-------------------------|--------------|---------------|-----------------------|
| 48x48 | 2665 | 779 | 937 | **649** |
| 48x64 | 3545 | 3545 | 1241 | **857** |
| 59x73 | 4876 | 2927 | 2241 | **1869** |

**What I learnt:** how to map an address to a set and tag on paper, and how row size decides which rows conflict (on 48x64, rows of B 4 apart share sets, so plain 8x8 blocking gives no improvement over the simple version). Writing a whole block at once beats writing half a block twice, and I learnt to measure every idea and keep the numbers.

## Assignment 4: Dynamic memory allocation

Explicit free-list allocator plus analysis of glibc behaviour and a set of memory-bug exercises.

- **Part 1:** free blocks kept in a doubly linked list (next/prev stored in the free payload), LIFO insertion at the root, coalescing for all four cases of freeing. Compared **LIFO vs address-ordered** free lists on the provided command traces.
- **Part 2:** observed how glibc reuses freed blocks across size classes (`glibc-reuse`).
- **Part 3:** found and fixed **all** the intentional bugs (scanf without `&`, uninitialised memory, off-by-one, double free, use after free, leaks, and others) using AddressSanitizer and valgrind.

**What I learnt:** how implicit, explicit and segregated free lists actually work, by watching the heap change after each allocation and free. I also learnt what each tool catches: compiler warnings point at some bugs at build time, ASan catches out-of-bounds and use-after-free, and valgrind catches what ASan misses (uninitialised reads, leaks).

## Assignment 5: Concurrent linked lists

Two thread-safe sorted linked lists in C++: one protected by a **single global lock**, one using **hand-over-hand (lock coupling)**. A benchmark measures throughput (ops/sec) for 1 to 64 threads.

![Throughput of the two lists on an M1 Air (8 cores), 20% updates](a5-concurrent-lists/throughput.png)

**Result (M1 Air, 8 cores, 20% updates):** the global lock beat hand-over-hand at every thread count, by roughly 5x at 1 thread and 8x at 64. Both lists lost throughput as threads were added, and flattened out once threads outnumbered the 8 cores.

**What I learnt:** how concurrency and threads interact, and that more fine-grained locking is not automatically faster. Hand-over-hand lets threads work in different parts of the list, but it takes and releases a lock at every step of a traversal, and that cost outweighed the extra parallelism here. I also learnt where each design sits: global lock, hand-over-hand, and the lazy list that comes after them.

---

## Tools used

C, C++ (`std::thread`, `std::mutex`), gdb, objdump, valgrind, AddressSanitizer / UBSan, make, Git, Linux (Ubuntu 24.04), macOS.

## Academic integrity note

This repository is my own work for the course, shared as a portfolio. The code is not meant to be copied for submission in any course.
