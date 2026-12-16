
#include <stdio.h>
#include <math.h>
#include "mha.h"

int main(void)
{
    float X[] = {
        1, 2, 3, 4,
        5, 6, 7, 8
    };

    float WQ[] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };

    float WK[16];
    float WV[16];
    float WO[16];

    for (int i = 0; i < 16; i++) {
        WK[i] = WQ[i];
        WV[i] = WQ[i];
        WO[i] = WQ[i];
    }

    float output[8] = {0};

    multi_head_attention(
        X, WQ, WK, WV, WO,
        output, 2, 4, 2
    );

    for (int i = 0; i < 8; i++) {
        printf("output[%d] = %.4f\n", i, output[i]);

        if (!isfinite(output[i])) {
            printf("MHA FAIL\n");
            return 1;
        }
    }

    printf("MHA PASS\n");

    return 0;
}
