
#include <stdio.h>
#include <stddef.h>

#include "tokenizer_bpe.h"
#include "bpe_random_fixtures.h"

#define MAX_TOKENS 4096

int main(void)
{
    BPETokenizer *tokenizer = bpe_tokenizer_load("model/tokenizer");

    if (tokenizer == NULL) {
        puts("FAIL: tokenizer load");
        return 1;
    }

    printf("Vocabulary: %zu\n", bpe_tokenizer_vocab_size(tokenizer));
    printf("Fixtures:   %zu\n\n", BPE_RANDOM_FIXTURE_COUNT);

    int failures = 0;

    for (size_t t = 0; t < BPE_RANDOM_FIXTURE_COUNT; t++) {
        const BPERandomFixture *fixture = &bpe_random_fixtures[t];

        int actual[MAX_TOKENS] = {0};

        int count = bpe_tokenizer_encode(
            tokenizer,
            fixture->input,
            actual,
            MAX_TOKENS
        );

        int failed = 0;

        if (count < 0) {
            failed = 1;
        } else if ((size_t)count != fixture->expected_count) {
            failed = 1;
        } else {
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
            printf("  Input: %s\n", fixture->input);

            if (count < 0) {
                puts("  C encoding failed");
            } else {
                printf("  Expected count: %zu\n", fixture->expected_count);
                printf("  Actual count:   %d\n", count);

                size_t limit = fixture->expected_count;
                if ((size_t)count < limit) {
                    limit = (size_t)count;
                }

                for (size_t i = 0; i < limit; i++) {
                    if (actual[i] != fixture->expected[i]) {
                        printf(
                            "  First mismatch at token %zu: "
                            "expected %d, got %d\n",
                            i,
                            fixture->expected[i],
                            actual[i]
                        );
                        break;
                    }
                }
            }
        }
    }

    bpe_tokenizer_free(tokenizer);

    printf(
        "\nRANDOM FIXTURE RESULTS: %zu passed, %d failed\n",
        BPE_RANDOM_FIXTURE_COUNT - (size_t)failures,
        failures
    );

    return failures ? 1 : 0;
}
