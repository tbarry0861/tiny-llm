#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "tokenizer_bpe.h"

#define MAX_TOKENS 4096
#define MAX_OUTPUT 16384

static int test_round_trip(
    const BPETokenizer *tokenizer,
    const char *input)
{
    int token_ids[MAX_TOKENS];
    char decoded[MAX_OUTPUT];

    int token_count = bpe_tokenizer_encode(
        tokenizer,
        input,
        token_ids,
        MAX_TOKENS
    );

    if (token_count < 0) {
        printf("FAIL: encoding: %s\n", input);
        return 0;
    }

    int decoded_length = bpe_tokenizer_decode(
        tokenizer,
        token_ids,
        (size_t)token_count,
        decoded,
        sizeof(decoded)
    );

    if (decoded_length < 0) {
        printf("FAIL: decoding: %s\n", input);
        return 0;
    }

    size_t input_length = strlen(input);

    if ((size_t)decoded_length != input_length ||
        memcmp(input, decoded, input_length) != 0) {
        printf("FAIL: mismatch: %s\n", input);
        return 0;
    }

    printf("PASS: %s (%d tokens)\n", input, token_count);
    return 1;
}

int main(void)
{
    BPETokenizer *tokenizer = bpe_tokenizer_load("model/tokenizer");

    if (!tokenizer) {
        fprintf(stderr, "Failed to load BPE tokenizer.\n");
        return 1;
    }

    const char *fixtures[] = {
        "Hello, Transformer!",
        "Romeo, oh Romeo, wherefore art thou?",
        "  leading and trailing spaces  ",
        "Don't stop believing.",
        "It's a test. We're checking contractions.",
        "Newlines\nand\t tabs.",
        "café",
        "naïve façade",
        "The quick brown fox jumps over the lazy dog.",
        "1234567890",
        "!@#$%^&*()_+-=[]{};':\",./<>?"
                "",
        /* Whitespace boundaries */
        " ",
        "     ",
        "\n",
        "\n\n",
        "\t\t",
        " leading",
        "trailing ",
        " multiple   spaces ",
        /* Unicode */
        "Καλημέρα",
        "Привет",
        "こんにちは",
        "你好",
        "안녕하세요",
        "café — naïve — résumé",
        "Hello 世界!",
        /* Repetition and longer sequences */
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "abcabcabcabcabcabcabcabc",
        "The quick brown fox. The quick brown fox.",
        "0123456789" "0123456789" "0123456789",
        /* Mixed punctuation and whitespace */
        "Hello,\n\tworld!  How's it going?",
        "Wait... what?! Really?!",
        "A_B-C+D=E/F\\G",
    };

    size_t fixture_count =
        sizeof(fixtures) / sizeof(fixtures[0]);

    size_t passed = 0;

    printf("Vocabulary: %zu\n", bpe_tokenizer_vocab_size(tokenizer));
    printf("Fixtures:   %zu\n\n", fixture_count);

    for (size_t i = 0; i < fixture_count; i++) {
        if (test_round_trip(tokenizer, fixtures[i]))
            passed++;
    }

    bpe_tokenizer_free(tokenizer);

    printf("\nROUND-TRIP RESULTS: %zu passed, %zu failed\n",
           passed, fixture_count - passed);

    return passed == fixture_count ? 0 : 1;
}