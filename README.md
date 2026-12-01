# CS 612: Computer Systems

Coursework for **CS 612: Computer Systems** at the Indian Institute of Technology Gandhinagar (Semester 1 2026). Most assignments are adapted from the CS:APP labs by R. E. Bryant and D. R. O'Hallaron (Carnegie Mellon University).

**Author:** Nishtha Doshi

## Contents

| # | Assignment | Language | Folder | Status |
|---|------------|----------|--------|--------|
| 0 | Sorted doubly linked list with strict memory safety | C | [`a0-linkedlist/`](a0-linkedlist) |
| 1 | Data Lab: bit-level integer puzzles | C | [`a1-datalab/`](a1-datalab) |
| 2 | Bomb Lab: reverse engineering an x86-64 binary | x86-64 / gdb | [`a2-bomblab/`](a2-bomblab) |
| 3 | Cache Lab: cache simulator and cache-friendly transpose | C | [`a3-cachelab/`](a3-cachelab) |
| 4 | Dynamic memory allocation | C | [`a4-malloc/`](a4-malloc) |
| 5 | Concurrent linked lists: global lock vs hand-over-hand | C++ | [`a5-concurrent-lists/`](a5-concurrent-lists) |

---

## Assignment 0: Sorted doubly linked list

A sorted, doubly linked list of strings in C with ten operations (`list_new`, `list_insert`, `list_remove_head/tail/all`, `list_dedup`, `list_find`, `list_merge`, and others).

- Keeps six pointer invariants true after every call (size, head/tail consistency, `prev`/`next` symmetry, `strcmp` ordering, owned string copies).
- Handles `NULL` arguments and **allocation failure** cleanly: if the string copy fails after the node was allocated, the node is released and the list is left unchanged.
- `list_merge` relinks existing nodes with no allocation; `list_size` is O(1).
- Tested with AddressSanitizer and UBSan, including traces where `malloc` fails at random. Result: **[N/15 traces passing, zero leaks]**.

**What I learnt:** [one or two sentences, e.g. the helper functions you wrote, a tricky bug you found].

## Assignment 1: Data Lab

Eighteen puzzles implemented using only bitwise and limited arithmetic operators under strict operator-count limits (e.g. `bitCount`, `howManyBits`, `isLessOrEqual`, `logicalShift`, saturating add).

- Worked from the two's complement representation instead of normal arithmetic.
- Score: **[X/84]** from the autograder, with **[N]** puzzles within the operator limit.

**What I learnt:** [your hardest puzzle and the trick that solved it].

## Assignment 2: Bomb Lab

Defused a six-phase binary bomb using only disassembly (`objdump`, `gdb`), with no source code.

- Phases covered string comparison, loops and condition codes, `switch` jump tables, fall-through with loops, `cmov`, and indexed array access.
- Only my write-up of the process is included here, not the answers.

**What I learnt:** [one line on how you used gdb breakpoints and registers; which phase was hardest and why].

## Assignment 3: Cache Lab

**Part A.** A cache simulator (`csim`) that models a write-back, write-allocate cache with LRU replacement, for any `s`, `E`, `b`. It reports hits, misses, evictions, and dirty bytes, and matches the reference simulator on the graded traces.

**Part B.** A matrix transpose tuned for a 1 KB direct-mapped cache (32 sets, 32-byte blocks) on 48x48, 48x64 and 59x73 matrices, using blocking and careful ordering of reads and writes.

| Size | Simple transpose misses | My misses |
|------|-------------------------|-----------|
| 48x48 | 2664 | [ ] |
| 48x64 | 3544 | [ ] |
| 59x73 | 4875 | [ ] |


**What I learnt:** [the key idea per size, e.g. block shape chosen from set-conflict arithmetic, how you handled the diagonal].

## Assignment 4: Dynamic memory allocation

Explicit free-list allocator built on top of the Lecture 15 reference allocator, plus analysis of glibc behaviour and a set of memory-bug exercises.

- **Part 1:** free blocks kept in a doubly linked list (next/prev stored in the free payload), LIFO insertion at the root, coalescing for all four cases of freeing. Compared **LIFO vs address-ordered** free lists on the provided command traces.
- **Part 2:** observed how glibc reuses freed blocks across size classes (`glibc-reuse`).
- **Part 3:** found and fixed [N] intentional bugs (scanf without `&`, uninitialised memory, off-by-one, double free, use after free, leaks, and others) using AddressSanitizer and valgrind.

**What I learnt:**

## Assignment 5: Concurrent linked lists

Two thread-safe sorted linked lists in C++: one protected by a **single global lock**, one using **hand-over-hand (lock coupling)**. A benchmark measures throughput (ops/sec) for 1 to 64 threads across read-heavy and write-heavy workloads.

**What I learnt:** 

---

## Tools used

C, C++ (`std::thread`, `std::mutex`), gdb, objdump, valgrind, AddressSanitizer / UBSan, make, Git, Linux (Ubuntu 24.04).

## Academic integrity note

This repository is my own work for the course, shared as a portfolio. The code is not meant to be copied for submission in any course. Where I used outside help (including LLM assistance), it is stated in the relevant assignment folder.
