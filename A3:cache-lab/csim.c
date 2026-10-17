/*
 * csim.c - CS612 Assignment 3, Part A: a cache simulator.
 *
 * Name:        Nishtha Doshi
 * Roll number: 26250029
 *
 * Design: (to be filled in once the simulator works)
 */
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

    printf("debug: S=%lu E=%lu B=%lu trace=%s\n", S, E, B, tracefile);
    printSummary(0, 0, 0, 0, 0);
    return 0;
}
