#include <stdio.h>
#include <math.h>

#include "transformer.h"

int main(void)
{
    const int seq_len = 2;
    const int embed_dim = 4;
    const int hidden_dim = 4;
    const int num_heads = 2;

    float input[] = {
        1.0f, 2.0f, 3.0f, 4.0f,
        2.0f, 1.0f, 4.0f, 3.0f
    };

    float identity[] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };

    float gamma[] = {1, 1, 1, 1};
    float beta[] = {0, 0, 0, 0};
    float bias[] = {0, 0, 0, 0};

    float output[8] = {0};

    int status = transformer_block(
        input,
        identity, identity, identity, identity,
        gamma, beta,
        identity, bias,
        identity, bias,
        gamma, beta,
        output,
        seq_len, embed_dim, num_heads, hidden_dim
    );

    if (status != 0) {
        puts("Transformer block execution FAILED");
        return 1;
    }

    for (int i = 0; i < 8; i++) {
        if (!isfinite(output[i])) {
            puts("Transformer block produced invalid output");
            return 1;
        }
    }

    puts("Transformer block output:");

    for (int i = 0; i < seq_len; i++) {
        for (int j = 0; j < embed_dim; j++)
            printf("%9.5f ", output[i * embed_dim + j]);

        printf("\n");
    }

    puts("TRANSFORMER BLOCK PASS");
    return 0;
}