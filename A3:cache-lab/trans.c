/*
 * trans.c - CS612 Assignment 3, Part B: matrix transpose B = A^T
 *
 * Name:        Nishtha Doshi
 * Roll number: 26250029
 *
 * Each transpose function must have a prototype of the form:
 *     void trans(int M, int N, int A[N][M], int B[M][N]);
 * A has N rows and M columns; B has M rows and N columns.
 *
 * A transpose function is evaluated by counting its misses on a 1 KB
 * direct-mapped cache with 32-byte blocks (s = 5, E = 1, b = 5).
 *
 * Rules (ASSIGNMENT.pdf, Section 5.3): at most 12 local variables of type
 * int per transpose function (helpers included); no other local types (no
 * long, no pointers); no arrays and no global or static variables except
 * the char ..._desc[] description strings; no malloc; no packing of several
 * values into one variable; no recursion; and A must not be modified.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - The function graded for Part B. Do not change its
 *     description string "Transpose submission": test-trans finds the
 *     graded function by this string.
 */
char transpose_submit_desc[] = "Transpose submission";

void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int block_row, row, col;
    int a0, a1, a2, a3, a4, a5, a6, a7;

    /* Work on 8 rows of A at a time (a "stripe") */
    for (block_row = 0; block_row + 8 <= N; block_row += 8) {
        for (col = 0; col < M; col++) {
            /* 1. Read 8 values going DOWN one column of A into locals */
            a0 = A[block_row][col];
            a1 = A[block_row + 1][col];
            a2 = A[block_row + 2][col];
            a3 = A[block_row + 3][col];
            a4 = A[block_row + 4][col];
            a5 = A[block_row + 5][col];
            a6 = A[block_row + 6][col];
            a7 = A[block_row + 7][col];

            /* 2. Write them as 8 neighbours ALONG one row of B */
            B[col][block_row]     = a0;
            B[col][block_row + 1] = a1;
            B[col][block_row + 2] = a2;
            B[col][block_row + 3] = a3;
            B[col][block_row + 4] = a4;
            B[col][block_row + 5] = a5;
            B[col][block_row + 6] = a6;
            B[col][block_row + 7] = a7;
        }
    }

    /* Leftover rows that don't fill a stripe (only 73x59: 73 = 9*8 + 1) */
    for (row = block_row; row < N; row++)
        for (col = 0; col < M; col++)
            B[col][row] = A[row][col];
}


/*
 * You may define and register more transpose functions below, to compare
 * strategies. Here is a simple one to get you started.
 */

/*
 * trans - A simple baseline transpose, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }
}

/* Variant 1: classic 8x8 blocking, copying straight from A to B */
char trans_block8_desc[] = "8x8 blocking";
void trans_block8(int M, int N, int A[N][M], int B[M][N])
{
    int ii, jj, i, j;

    for (ii = 0; ii < N; ii += 8)
        for (jj = 0; jj < M; jj += 8)
            for (i = ii; i < ii + 8 && i < N; i++)
                for (j = jj; j < jj + 8 && j < M; j++)
                    B[j][i] = A[i][j];
}

/* Variant 2: 4-row stripes, same idea as the final version but 4 rows at a time */
char trans_stripe4_desc[] = "4-row stripes";
void trans_stripe4(int M, int N, int A[N][M], int B[M][N])
{
    int block_row, row, col;
    int a0, a1, a2, a3;

    for (block_row = 0; block_row + 4 <= N; block_row += 4) {
        for (col = 0; col < M; col++) {
            a0 = A[block_row][col];
            a1 = A[block_row + 1][col];
            a2 = A[block_row + 2][col];
            a3 = A[block_row + 3][col];

            B[col][block_row]     = a0;
            B[col][block_row + 1] = a1;
            B[col][block_row + 2] = a2;
            B[col][block_row + 3] = a3;
        }
    }
    for (row = block_row; row < N; row++)
        for (col = 0; col < M; col++)
            B[col][row] = A[row][col];
}

/*
 * registerFunctions - Registers your transpose functions with test-trans.
 *     At run time, test-trans evaluates every registered function and
 *     prints its miss count. This lets you compare several strategies in
 *     one run.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);
    // registerTransFunction(trans_block8, trans_block8_desc);
    // registerTransFunction(trans_stripe4, trans_stripe4_desc);

}

/*
 * is_transpose - Returns 1 if B is the transpose of A, else 0. You can call
 *     it while debugging. It is not counted by test-trans unless you call it
 *     inside a registered function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
