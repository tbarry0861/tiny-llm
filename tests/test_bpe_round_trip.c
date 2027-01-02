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

static int test_decoder_boundaries(
    const BPETokenizer *tokenizer)
{
    int passed = 0;
    int total = 0;

    char output[MAX_OUTPUT];
    int valid_tokens[MAX_TOKENS];

    int valid_count = bpe_tokenizer_encode(
        tokenizer,
        "Hello",
        valid_tokens,
        MAX_TOKENS
    );

    if (valid_count <= 0) {
        printf("FAIL: boundary test setup\n");
        return 0;
    }

    /* Empty sequence */
    total++;
    if (bpe_tokenizer_decode(
            tokenizer, NULL, 0, output, sizeof(output)) == 0 &&
        output[0] == '\0') {
        printf("PASS: empty token sequence\n");
        passed++;
    } else {
        printf("FAIL: empty token sequence\n");
    }

    /* Negative token ID */
    int negative_id = -1;
    total++;
    if (bpe_tokenizer_decode(
            tokenizer, &negative_id, 1, output, sizeof(output)) == -1) {
        printf("PASS: negative token ID rejected\n");
        passed++;
    } else {
        printf("FAIL: negative token ID accepted\n");
    }

    /* Token ID equal to vocabulary size */
    int invalid_id = (int)bpe_tokenizer_vocab_size(tokenizer);
    total++;
    if (bpe_tokenizer_decode(
            tokenizer, &invalid_id, 1, output, sizeof(output)) == -1) {
        printf("PASS: out-of-range token ID rejected\n");
        passed++;
    } else {
        printf("FAIL: out-of-range token ID accepted\n");
    }

    /* Insufficient output capacity */
    char small_output[1];
    total++;
    if (bpe_tokenizer_decode(
            tokenizer, valid_tokens, (size_t)valid_count,
            small_output, sizeof(small_output)) == -1) {
        printf("PASS: insufficient output capacity rejected\n");
        passed++;
    } else {
        printf("FAIL: insufficient output capacity accepted\n");
    }

    /* NULL output */
    total++;
    if (bpe_tokenizer_decode(
            tokenizer, valid_tokens, (size_t)valid_count,
            NULL, MAX_OUTPUT) == -1) {
        printf("PASS: NULL output rejected\n");
        passed++;
    } else {
        printf("FAIL: NULL output accepted\n");
    }

    /* NULL token IDs with nonzero count */
    total++;
    if (bpe_tokenizer_decode(
            tokenizer, NULL, 1, output, sizeof(output)) == -1) {
        printf("PASS: NULL token IDs rejected\n");
        passed++;
    } else {
        printf("FAIL: NULL token IDs accepted\n");
    }

    /* Zero output capacity */
    total++;
    if (bpe_tokenizer_decode(
            tokenizer, valid_tokens, (size_t)valid_count,
            output, 0) == -1) {
        printf("PASS: zero output capacity rejected\n");
        passed++;
    } else {
        printf("FAIL: zero output capacity accepted\n");
    }

    printf("\nDECODER BOUNDARY RESULTS: %d passed, %d failed\n",
           passed, total - passed);

    return passed == total;
}

static int test_encoder_boundaries(
    const BPETokenizer *tokenizer)
{
    int passed = 0;
    int total = 0;
    int tokens[MAX_TOKENS];

    /* Insufficient token capacity */
    total++;
    if (bpe_tokenizer_encode(
            tokenizer, "Hello, Transformer!", tokens, 1) == -1) {
        printf("PASS: insufficient token capacity rejected\n");
        passed++;
    } else {
        printf("FAIL: insufficient token capacity accepted\n");
    }

    /* NULL input */
    total++;
    if (bpe_tokenizer_encode(
            tokenizer, NULL, tokens, MAX_TOKENS) == -1) {
        printf("PASS: NULL input rejected\n");
        passed++;
    } else {
        printf("FAIL: NULL input accepted\n");
    }

    /* NULL token buffer with nonzero capacity */
    total++;
    if (bpe_tokenizer_encode(
            tokenizer, "Hello", NULL, MAX_TOKENS) == -1) {
        printf("PASS: NULL token buffer rejected\n");
        passed++;
    } else {
        printf("FAIL: NULL token buffer accepted\n");
    }

    /* Empty input */
    total++;
    if (bpe_tokenizer_encode(
            tokenizer, "", tokens, MAX_TOKENS) == 0) {
        printf("PASS: empty input accepted\n");
        passed++;
    } else {
        printf("FAIL: empty input rejected\n");
    }

    /* NULL tokenizer */
    total++;
    if (bpe_tokenizer_encode(
            NULL, "Hello", tokens, MAX_TOKENS) == -1) {
        printf("PASS: NULL tokenizer rejected\n");
        passed++;
    } else {
        printf("FAIL: NULL tokenizer accepted\n");
    }

    printf("\nENCODER BOUNDARY RESULTS: %d passed, %d failed\n",
           passed, total - passed);

    return passed == total;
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

    int boundaries_passed = test_decoder_boundaries(tokenizer);

    int encoder_boundaries_passed = test_encoder_boundaries(tokenizer);

    bpe_tokenizer_free(tokenizer);

    printf("\nROUND-TRIP RESULTS: %zu passed, %zu failed\n",
           passed, fixture_count - passed);

    return passed == fixture_count &&
       boundaries_passed &&
       encoder_boundaries_passed ? 0 : 1;
    }