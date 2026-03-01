/* 
 * trans.c - Matrix transpose
 * Name: Chenglin Liu
 * Illinois Tech Username: cliu143
 * Number: A20563463
 */

#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

char transpose_submit_desc[] = "Transpose submission";

void transpose_submit(int M, int N, int A[N][M], int B[M][N]) {
    int i, j, k, l;
    int a0, a1, a2, a3, a4, a5, a6, a7;

    if (M == 32 && N == 32) {
        for (i = 0; i < 32; i += 8) {
            for (j = 0; j < 32; j += 8) {
                for (k = i; k < i + 8; k++) {
                    a0 = 0;
                    a1 = 0;
                    for (l = j; l < j + 8; l++) {
                        if (k != l) {
                            B[l][k] = A[k][l];
                        } else {
                            a0 = A[k][l];
                            a1 = k;
                        }
                    }
                    if (i == j) {
                        B[a1][a1] = a0;
                    }
                }
            }
        }
    } else if (M == 64 && N == 64) {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                for (k = i; k < i + 4; k++) {
                    a0 = A[k][j + 0];
                    a1 = A[k][j + 1];
                    a2 = A[k][j + 2];
                    a3 = A[k][j + 3];
                    a4 = A[k][j + 4];
                    a5 = A[k][j + 5];
                    a6 = A[k][j + 6];
                    a7 = A[k][j + 7];

                    B[j + 0][k] = a0;
                    B[j + 1][k] = a1;
                    B[j + 2][k] = a2;
                    B[j + 3][k] = a3;

                    B[j + 0][k + 4] = a4;
                    B[j + 1][k + 4] = a5;
                    B[j + 2][k + 4] = a6;
                    B[j + 3][k + 4] = a7;
                }

                for (l = j; l < j + 4; l++) {
                    a0 = A[i + 4][l];
                    a1 = A[i + 5][l];
                    a2 = A[i + 6][l];
                    a3 = A[i + 7][l];

                    a4 = B[l][i + 4];
                    a5 = B[l][i + 5];
                    a6 = B[l][i + 6];
                    a7 = B[l][i + 7];

                    B[l][i + 4] = a0;
                    B[l][i + 5] = a1;
                    B[l][i + 6] = a2;
                    B[l][i + 7] = a3;

                    B[l + 4][i + 0] = a4;
                    B[l + 4][i + 1] = a5;
                    B[l + 4][i + 2] = a6;
                    B[l + 4][i + 3] = a7;
                }

                for (k = i + 4; k < i + 8; k++) {
                    a0 = A[k][j + 4];
                    a1 = A[k][j + 5];
                    a2 = A[k][j + 6];
                    a3 = A[k][j + 7];

                    B[j + 4][k] = a0;
                    B[j + 5][k] = a1;
                    B[j + 6][k] = a2;
                    B[j + 7][k] = a3;
                }
            }
        }
    } else {
        for (i = 0; i < N; i += 16) {
            for (j = 0; j < M; j += 16) {
                for (k = i; k < i + 16 && k < N; k++) {
                    for (l = j; l < j + 16 && l < M; l++) {
                        B[l][k] = A[k][l];
                    }
                }
            }
        }
    }
}

char trans_desc[] = "Simple row-wise scan transpose";

void trans(int M, int N, int A[N][M], int B[M][N]) {
    int i, j;
    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            B[j][i] = A[i][j];
        }
    }
}

void registerFunctions() {
    registerTransFunction(transpose_submit, transpose_submit_desc);
    registerTransFunction(trans, trans_desc);
}

int is_transpose(int M, int N, int A[N][M], int B[M][N]) {
    int i, j;
    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
