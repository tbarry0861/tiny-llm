
#include <stdio.h>
#include <string.h>

#include "tokenizer_bpe.h"
#include "bpe_edge_fixtures.h"

#define MAX_TOKENS 256

int main(void)
{
    BPETokenizer *tokenizer =
        bpe_tokenizer_load("model/tokenizer");

    if (!tokenizer) {
        puts("FAIL: tokenizer load");
        return 1;
    }

    printf("Vocabulary: %zu\n",
           bpe_tokenizer_vocab_size(tokenizer));
    printf("Fixtures:   %zu\n\n",
           BPE_EDGE_FIXTURE_COUNT);

    int failures = 0;

    for (size_t t = 0; t < BPE_EDGE_FIXTURE_COUNT; t++) {
        int actual[MAX_TOKENS] = {0};

        const BPEEdgeFixture *fixture =
            &bpe_edge_fixtures[t];

        int count = bpe_tokenizer_encode(
            tokenizer,
            fixture->input,
            actual,
            MAX_TOKENS
        );

        int failed =
            count < 0 ||
            (size_t)count != fixture->expected_count;

        if (!failed) {
            for (int i = 0; i < count; i++) {
                if (actual[i] != fixture->expected[i]) {
                    failed = 1;
                    break;
                }
            }
        }

        if (failed) {
            failures++;

            printf("FAIL [%zu]\n", t + 1);

            printf("  Expected:");
            for (size_t i = 0;
                 i < fixture->expected_count; i++)
                printf(" %d", fixture->expected[i]);

            printf("\n  Actual:  ");

            if (count < 0) {
                printf("ENCODING ERROR");
            } else {
                for (int i = 0; i < count; i++)
                    printf(" %d", actual[i]);
            }

            putchar('\n');
        }
    }

    bpe_tokenizer_free(tokenizer);

    printf("\nEDGE FIXTURE RESULTS: %zu passed, %d failed\n",
           BPE_EDGE_FIXTURE_COUNT - (size_t)failures,
           failures);

    return failures ? 1 : 0;
}
