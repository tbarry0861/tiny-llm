#include <stdio.h>
#include <math.h>

#include "transformer.h"

int main(void)
{
    /* Two tokens, embedding dimension 2 */
    const int seq_len = 2;
    const int embed_dim = 2;
    const int hidden_dim = 3;

    float input[] = {
        1.0f, 2.0f,
        3.0f, 4.0f
    };

    /* W1: 2 x 3 */
    float W1[] = {
        1.0f, 0.0f, 1.0f,
        0.0f, 1.0f, 1.0f
    };

    float b1[] = {0.0f, 0.0f, 0.0f};

    /* W2: 3 x 2 */
    float W2[] = {
        1.0f, 0.0f,
        0.0f, 1.0f,
        1.0f, 1.0f
    };

    float b2[] = {0.0f, 0.0f};

    float output[4] = {0};

    int status = feed_forward(
        input, W1, b1, W2, b2, output,
        seq_len, embed_dim, hidden_dim
    );

    if (status != 0) {
        printf("FFN execution failed\n");
        return 1;
    }

    for (int i = 0; i < 4; i++) {
        if (!isfinite(output[i])) {
            printf("FFN produced invalid output\n");
            return 1;
        }
    }

    printf("FFN output:\n");

    for (int i = 0; i < 2; i++) {
        printf("%.6f %.6f\n",
               output[i * 2],
               output[i * 2 + 1]);
    }

    printf("FFN PASS\n");
    return 0;
}