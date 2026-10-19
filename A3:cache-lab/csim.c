/*
 * csim.c - CS612 Assignment 3, Part A: a cache simulator.
 *
 * Name:        Nishtha Doshi
 * Roll number: 26250029
 *
 * Replace this comment with a short description of your design: how you
 * store the sets and lines, how you choose the LRU victim, and how you track
 * dirty lines.
 */
// #include "cachelab.h"

// int main(int argc, char *argv[])
// {
//     printSummary(0, 0, 0, 0, 0);
//     return 0;
// }
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "cachelab.h"

static int s_bits, b_bits;
static unsigned long S, E, B;
static int verbose = 0;

static void usage(char *prog)
{
    printf("Usage: %s [-hv] -s <s> -E <E> -b <b> -t <tracefile>\n", prog);
}
typedef struct {
    int valid;
    int dirty;
    unsigned long tag;
    unsigned long lru; 
} line_t;

static line_t *cache;
static int hits = 0, misses = 0, evictions = 0;
static unsigned long clock_tick = 0;
static unsigned long dirty_evicted = 0; 

static void access_cache(unsigned long addr, int is_store)
{
    unsigned long set = (addr >> b_bits) & (S - 1);
    unsigned long tag = addr >> (s_bits + b_bits);
    line_t *lines = &cache[set * E];
    unsigned long i, victim = 0;
    int found_invalid = 0;
    clock_tick++;

    for (i = 0; i < E; i++) {
        if (lines[i].valid && lines[i].tag == tag) {
            hits++;
            lines[i].lru = clock_tick;
            if (is_store)
                lines[i].dirty = 1;
            if (verbose) printf(" hit");
            return;
        }
    }
    misses++;
    if (verbose) printf(" miss");

    for (i = 0; i < E; i++) {
        if (!lines[i].valid) {
            victim = i;
            found_invalid = 1;
            break;
        }
        if (lines[i].lru < lines[victim].lru) 
            victim = i;
    }
    if (!found_invalid) {
        evictions++;
        if (verbose) printf(" eviction");
        if (lines[victim].dirty) {
            dirty_evicted += B;
            if (verbose) printf(" writeback");
        }
    }
    lines[victim].valid = 1;
    lines[victim].tag = tag;
    lines[victim].lru = clock_tick;
    lines[victim].dirty = is_store ? 1 : 0;
}

int main(int argc, char *argv[])
{
    int opt, s = -1, e = -1, b = -1;
    char *tracefile = NULL;

    while ((opt = getopt(argc, argv, "hvs:E:b:t:")) != -1) {
        switch (opt) {
        case 'h': usage(argv[0]); return 0;
        case 'v': verbose = 1; break;
        case 's': s = atoi(optarg); break;
        case 'E': e = atoi(optarg); break;
        case 'b': b = atoi(optarg); break;
        case 't': tracefile = optarg; break;
        default:  usage(argv[0]); return 1;
        }
    }
    if (s < 0 || e < 1 || b < 0 || s + b > 63 || tracefile == NULL) {
        usage(argv[0]);
        return 1;
    }
    s_bits = s;
    b_bits = b;
    S = 1UL << s;
    E = (unsigned long)e;
    B = 1UL << b;
    cache = calloc(S * E, sizeof(line_t));
    if (cache == NULL) {
        fprintf(stderr, "calloc failed\n");
        return 1;
    }
    FILE *fp = fopen(tracefile, "r");
    if (fp == NULL) {
        perror(tracefile);
        free(cache); 
        return 1;
    }
    char op;
    unsigned long addr;
    int size;
       while (fscanf(fp, " %c %lx,%d", &op, &addr, &size) == 3) {
       if (op == 'I')
           continue;
       if (verbose)
           printf("%c %lx,%d", op, addr, size);
       if (op == 'L') {                 
            access_cache(addr, 0);
       } else if (op == 'S') {
            access_cache(addr, 1);
        } else if (op == 'M') {
            access_cache(addr, 0); 
            access_cache(addr, 1);       
        }       
       if (verbose)
           printf("\n");
   }

    fclose(fp);
    
    unsigned long dirty_in_cache = 0;
    unsigned long j;
    for (j = 0; j < S * E; j++)
        if (cache[j].valid && cache[j].dirty)
            dirty_in_cache += B;

    printSummary(hits, misses, evictions, dirty_in_cache, dirty_evicted);
    free(cache);
    return 0;
}