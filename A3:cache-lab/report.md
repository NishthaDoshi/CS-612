void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int ii, jj, i, j;

    if (M == 48 && N == 48) {
        for (ii = 0; ii < N; ii += 8)
            for (jj = 0; jj < M; jj += 8)
                for (i = ii; i < ii + 8; i++)
                    for (j = jj; j < jj + 8; j++)
                        B[j][i] = A[i][j];
    } else {
        for (i = 0; i < N; i++)
            for (j = 0; j < M; j++)
                B[j][i] = A[i][j];
    }
}
Results: Function 0 (2 total): Transpose submission
Step 1: Validating and generating memory traces
Step 2: Evaluating performance (s=5, E=1, b=5)
func 0 (Transpose submission): hits:3837, misses:779, evictions:747

Function 1 (2 total): Simple row-wise scan transpose
Step 1: Validating and generating memory traces
Step 2: Evaluating performance (s=5, E=1, b=5)
func 1 (Simple row-wise scan transpose): hits:1951, misses:2665, evictions:2633

Summary for official submission (func 0): correctness=1 misses=779