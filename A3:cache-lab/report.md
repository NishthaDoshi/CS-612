# CS 612 Assignment 3: Cache Lab Report

**Name:** Nishtha Doshi  **Roll number:** 26250029
**Git commit count:** [N]. I did not keep a git repo inside the lab folder. My history is in my course repo on GitHub (CS-612, folder A3:cache-lab), which my submit script pushes to. That repo has 45 commits in total, 9 of them for this assignment.

**Results (`./driver.py`):** Part A 40/40. Part B: 649, 857 and 1869 misses, full points on all three. Total 80/80 autograded.

## Terms

- **Block:** the chunk of memory the cache moves around (B = 2^b bytes).
- **Set:** a group of slots. An address can only go in the set its index bits choose (S = 2^s sets).
- **Line:** one slot in a set. It has a valid bit, a tag, a dirty bit (and an LRU time in my code).
- **Tag:** the high bits of an address. It says which block is in a line.
- **Hit / miss:** the block is already in the set / it is not.
- **Eviction:** a miss that throws out a valid line because the set is full.
- **Write-back:** evicting a dirty (written) line writes its whole block to memory, so I add B bytes.

## Part A: cache simulator

**1. Storage, set and tag.** After reading `-s -E -b`, I compute `S = 1 << s` and `B = 1 << b`, then `calloc` one flat array of `S*E` lines (calloc also makes every valid bit 0). Set `k` uses lines `k*E` to `k*E+E-1`. For an address:

- `set = (addr >> b) & (S - 1)`
- `tag = addr >> (s + b)`

If `s = 0`, then `S - 1 = 0`, so the set is always 0 (fully associative).

Example from `wb.trace` with s=1, b=2: address `8` is `1000` in binary. Offset = 0, set = `(8>>2)&1 = 0`, tag = `8>>3 = 1`. Address 0 is also set 0 but tag 0, so with E=1 they evict each other. This is the `L 8,4` line, where I print `miss eviction writeback`, same as `csim-ref`.

**2. LRU and dirty lines.** A global counter `clock_tick` goes up by 1 on every access, and I copy it into any line I touch. On a miss I scan the set: an invalid line is used first (no eviction); if all lines are valid, I evict the one with the smallest time, which is the least recently used. A store sets the dirty bit (on a hit, or when filling after a miss). Evicting a dirty line adds `B` to `dirty_evicted`. At the end I count the valid dirty lines times `B` to get `dirty_in_cache`. An `M` is a load and then a store, so the second access always hits.

**3. A bug.** After adding dirty bits, my last line was still `printSummary(hits, misses, evictions, 0, 0)`. I computed `dirty_in_cache` but never passed it, so the dirty numbers would always be 0. I noticed this when reading my code before the `wb.trace` test. After the fix, `wb.trace` gave `hits:8 misses:8 evictions:6 dirty_bytes_in_cache:4 dirty_bytes_evicted:20`, as expected. [EDIT to match what really happened.] Two smaller problems: at first the container's `csim.c` was still the stub (output was all zeros, and `grep -c getopt csim.c` gave 0), and a leftover `debug:` line showed up in a `diff` against `csim-ref -v`.

I built it in steps and checked each with `diff` against `csim-ref -v`. `./test-csim` now matches the reference on all 12 cases.
