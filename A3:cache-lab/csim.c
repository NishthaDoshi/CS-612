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

        printf("debug: S=%lu E=%lu B=%lu trace=%s\n", S, E, B, tracefile);  /* delete in step 4 */

    FILE *fp = fopen(tracefile, "r");
    if (fp == NULL) {
        perror(tracefile);
        return 1;
    }
    char op;
    unsigned long addr;
    int size;
    while (fscanf(fp, " %c %lx,%d", &op, &addr, &size) == 3) {
        if (op == 'I')
            continue;                    /* data cache only */
        // if (verbose)
        //     printf("%c %lx,%d\n", op, addr, size);
        unsigned long set = (addr >> b_bits) & (S - 1);
        unsigned long tag = addr >> (s_bits + b_bits);
        if (verbose)
            printf("%c %lx,%d set=%lu tag=%lx\n", op, addr, size, set, tag);
    }
    fclose(fp);

    printSummary(0, 0, 0, 0, 0);
    return 0;
}