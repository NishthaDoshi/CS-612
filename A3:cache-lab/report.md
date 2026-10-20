# CS 612 Assignment 3: Cache Lab Report

**Name:** Nishtha Doshi  **Roll number:** 26250029
**Git commit count:** 46 in total in my course repo (11 touch this assignment's folder). I did not keep a git repo inside the lab folder. My history is in my course repo on GitHub (`CS-612`, folder `A3:cache-lab`), which my submit script pushes to.


**Results (`./driver.py`):** Part A 40/40. Part B: 649, 857 and 1869 misses, full points on all three. Total 80/80 autograded.

## Terms

- **Block:** the chunk of memory the cache moves around (its size is 2^b bytes).
- **Set:** a group of slots. An address can only go in the set its index bits choose (S = 2^s sets).
- **Line:** one slot in a set. It has a valid bit, a tag, a dirty bit (and an LRU time in my code).
- **Tag:** the high bits of an address. It says which block is in a line.
- **Hit / miss:** the block is already in the set / it is not.
- **Eviction:** a miss that throws out a valid line because the set is full.
- **Write-back:** evicting a dirty (written) line writes its whole block to memory, so I add the block size in bytes.

## Part A: cache simulator

**1. Storage, set and tag.** After reading `-s -E -b`, I compute `S = 1 << s` and `B = 1 << b`, then `calloc` one flat array of `S*E` lines (calloc also makes every valid bit 0). Set `k` uses lines `k*E` to `k*E+E-1`. For an address:

- `set = (addr >> b) & (S - 1)`
- `tag = addr >> (s + b)`

If `s = 0`, then `S - 1 = 0`, so the set is always 0 (fully associative).

Example from `wb.trace` with s=1, b=2: address `8` is `1000` in binary. Offset = 0, set = `(8>>2)&1 = 0`, tag = `8>>3 = 1`. Address 0 is also set 0 but tag 0, so with E=1 they evict each other. This is the `L 8,4` line, where I print `miss eviction writeback`, same as `csim-ref`.

**2. LRU and dirty lines.** A global counter `clock_tick` goes up by 1 on every access, and I copy it into any line I touch. On a miss I scan the set: an invalid line is used first (no eviction); if all lines are valid, I evict the one with the smallest time, which is the least recently used. A store sets the dirty bit (on a hit, or when filling after a miss). Evicting a dirty line adds `B` to `dirty_evicted`. At the end I count the valid dirty lines times `B` to get `dirty_in_cache`. An `M` is a load and then a store, so the second access always hits.

**3. A bug.** After adding dirty bits in step 6, my last line still read `printSummary(hits, misses, evictions, 0, 0)`. I had written code to compute `dirty_in_cache` and kept a `dirty_evicted` counter, but I never passed them in, so the two dirty fields would always have printed 0. I found it when I had my code reviewed before running the `wb.trace` test: I saw that `dirty_in_cache` was computed and never used. After changing the call to `printSummary(hits, misses, evictions, dirty_in_cache, dirty_evicted)`, `wb.trace` gave `hits:8 misses:8 evictions:6 dirty_bytes_in_cache:4 dirty_bytes_evicted:20`, which matches the handout.

## Part B: transpose

 
Test cache: 32 sets, 1 line each, 32-byte blocks (8 ints). A and B start at multiples of 4096, so both start in set 0.
 
**Final method (all sizes).** I take 8 rows of A at a time. For each column I read `A[r..r+7][col]` into 8 locals, then write them to `B[col][r..r+7]`, 8 neighbours in one row of B. I use 11 int locals (limit 12). Leftover rows (73 = 9*8 + 1) use a plain loop. Locals cost nothing because stack accesses are not traced.
 
**Other strategies I tried.** I tried two variants (no longer in the submitted `trans.c`, see Notes): plain 8x8 blocking, and 4-row stripes (the same as my final idea, but 4 rows at a time). Misses from `./test-trans`:

| Strategy | M=48, N=48 | M=48, N=64 | M=59, N=73 |
|---|---|---|---|
| Simple row-wise (handout) | 2665 | 3545 | 4876 |
| 8x8 blocking | 779 | 3545 | 2927 |
| 4-row stripes | 937 | 1241 | 2241 |
| **8-row stripes (final)** | **649** | **857** | **1869** |

**Reading the table.** 8x8 blocking on 48x64 (3545) equals the simple transpose exactly. My explanation: B rows there are 256 bytes, so B rows 4 apart share sets, and the 8 B rows of a block fit in only 4 sets. I did not check this block by block. 4-row stripes write only half a B block (16 of 32 bytes) at a time, and the other half comes a stripe later, after the block is often evicted, so B blocks miss about twice. That predicts 288 + 2*288 = 864 on 48x48 (measured 937) and 384 + 2*384 = 1152 on 48x64 (measured 1241). The 8-row stripes write a whole block at once, which is why they are lowest everywhere.
 
### M = 48, N = 48
 
- **Row size:** A and B rows are both 48*4 = 192 bytes = 6 blocks.
- **Conflicts:** row `i` starts in set `6i mod 32`. Rows `k` apart collide when `6k` is a multiple of 32, first at k = 16. So rows 16 apart collide, in both A and B. Also `A[i][j]` and `B[i][j]` are both in set `(6i + j/8) mod 32`.
- **Why the final method works:** 8 consecutive rows of A start in sets 0, 6, 12, 18, 24, 30, 4, 10 (plus a shift), all different, so they do not evict each other. Each A line serves 8 columns, so 7 of 8 reads hit. The 8 writes into `B[col][r..r+7]` are one aligned block, so they cost one miss. The minimum is 288 + 288 = 576 (computed from block counts). I got 649, so 73 extra.
- **The diagonal:** `A[i][i]` and `B[i][i]` are in the same set but have different tags. In my trace (`./csim-ref -v -s 5 -E 1 -b 5 -t trace.f0`), A starts at `0x12b000` and B at `0x16b000`, so `A[0][0]` and `B[0][0]` are both in set 0. Lines 8-15 load `A[0..7][0]` (8 misses). Line 16, `S 16b000` (`B[0][0]`), is a `miss eviction`: it evicts the A line holding `A[0][0]`. The next column then reads `A[0][1]` (line 24, `L 12b004`), which should have been a hit, but it is `miss eviction writeback`. The same happens for row 1: `S 16b0c0` (line 32) evicts the A line for row 1, and `A[1][2]` (line 41, `L 12b0c8`) misses, while `A[1][1]` (line 25, `L 12b0c4`) hits. So each diagonal column costs about one extra A miss. I did not count how many of the 73 extra misses this explains, so I call it one source.

### M = 48, N = 64 

- **Row size:** A row = 48*4 = 192 bytes (6 blocks). B row = 64*4 = 256 bytes (8 blocks).
- **Conflicts:** A rows 16 apart collide (6*16 = 96 = 3*32). B row `j` starts in set `8j mod 32`, so B rows 4 apart collide (8*4 = 32).
- **Why the final method works:** the 8 A lines per column are in different sets, so they stay for 8 columns. Each group of 8 writes fills one whole B block, so the 4-row conflict in B does not hurt. Minimum is 384 + 384 = 768. I got 857, so 89 extra.

### M = 59, N = 73

- **Row size:** A row = 59*4 = 236 bytes. B row = 73*4 = 292 bytes. Neither is a multiple of 32, so rows do not line up with block edges.
- **Conflicts:** two A rows `k` apart start in the same set only if `236k` is a multiple of 1024, which needs `k = 256` (same for B with `292k`). With under 256 rows, no two rows start in the same set. But rows are about 7.4 (A) or 9.1 (B) blocks long, so they still overlap in sets along their length: conflicts are scattered, not regular.
- **Why the final method works, and its limit:** reading 8 A rows per column still reuses each A line for about 8 columns. From `trace.f0` I counted 819 misses on A loads and 1050 on B stores (1869 total). Each matrix has about 539 blocks, so the minimum is about 539 each: about 280 extra on A and about 511 extra on B. The larger B number fits unaligned writes: `B[col][r..r+7]` starts at byte `292*col + 4*r`, often not a multiple of 32, so the 8 writes can span two blocks. Straddling cannot explain the extra 280 on A (I read single ints there); I think they come from scattered set overlaps where B writes evict A lines about to be read. 1869 is under the 2100 limit, so I stopped here.


### Notes

- My simple-transpose counts (2665, 3545, 4876) are each 1 higher than the handout's (2664, 3544, 4875). I did not change anything to cause this, and I think it is an environment difference.
- I removed the two variant functions from trans.c before submitting, because registering four functions made test-trans time out in my container. Their miss counts above were measured before that.