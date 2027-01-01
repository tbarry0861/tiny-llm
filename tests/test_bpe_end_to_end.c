
#include <stdio.h>
#include <string.h>

#include "tokenizer_bpe.h"

typedef struct {
    const char *input;
    const int *expected;
    size_t expected_count;
} TestCase;

static const int expected_hello[] =
    {39,414,78,11,761,81,890,962,76,272,0};

static const int expected_romeo[] =
    {49,348,78,11,286,71,749,78,11,721,555,738,343,30};

static const int expected_spaces[] =
    {220,996,339,295,298,256,351,421,295,412,64,66,278,220,220};

static const int expected_to_be[] =
    {396,304,11,529,321,287,304,13};

static const int expected_hello_case[] =
    {39,692,521,292,273,78,489,68,43,43,78};

static const int expected_lines[] =
    {43,460,567,13,198,43,460,785,78,13,198};

static const int expected_numbers[] =
    {16,17,18,19,20,220,520,288,537,423,84,771,30,0};

static const int expected_contractions[] =
    {66,300,668,331,457,519,6,264};

static const int expected_mixed[] =
    {39,414,78,16,17,18,86,270,312};

static const int expected_cafe[] =
    {66,64,69,127,102};

static const int expected_chinese[] =
    {160,116,255,162,244,229};

static const int expected_emoji[] =
    {172,253,246,222};

static const TestCase tests[] = {
    {"Hello, Transformer!", expected_hello, 11},

    {"Romeo, oh Romeo, wherefore art thou?",
     expected_romeo, 14},

    {"  leading and trailing spaces  ",
     expected_spaces, 15},

    {"To be, or not to be.",
     expected_to_be, 8},

    {"HELLO hello HeLLo",
     expected_hello_case, 11},

    {"Line one.\nLine two.\n",
     expected_lines, 11},

    {"12345 -- punctuation?!",
     expected_numbers, 14},

    {"can't we'll they're",
     expected_contractions, 8},

    {"Hello123world",
     expected_mixed, 9},

    {"caf\xc3\xa9",
     expected_cafe, 5},

    {"\xe4\xb8\xad\xe6\x96\x87",
     expected_chinese, 6},

    {"\xf0\x9f\x98\x80",
     expected_emoji, 4}
};

#define TEST_COUNT (sizeof(tests) / sizeof(tests[0]))
#define MAX_TOKENS 128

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

    printf("Merges:     %zu\n",
           bpe_tokenizer_merge_count(tokenizer));

    printf("Test cases: %zu\n\n", TEST_COUNT);

    int failures = 0;

    for (size_t t = 0; t < TEST_COUNT; t++) {
        int actual[MAX_TOKENS] = {0};

        int count = bpe_tokenizer_encode(
            tokenizer,
            tests[t].input,
            actual,
            MAX_TOKENS
        );

        int failed = count < 0 ||
                     (size_t)count != tests[t].expected_count;

        if (!failed) {
            for (int i = 0; i < count; i++) {
                if (actual[i] != tests[t].expected[i]) {
                    failed = 1;
                    break;
                }
            }
        }

        if (failed) {
            failures++;

            printf("FAIL [%zu]: %s\n", t + 1, tests[t].input);

            printf("  Expected:");
            for (size_t i = 0; i < tests[t].expected_count; i++)
                printf(" %d", tests[t].expected[i]);

            printf("\n  Actual:  ");
            if (count < 0) {
                printf("ENCODING ERROR");
            } else {
                for (int i = 0; i < count; i++)
                    printf(" %d", actual[i]);
            }

            putchar('\n');
        } else {
            printf("PASS [%zu]: %s\n", t + 1, tests[t].input);
        }
    }

    bpe_tokenizer_free(tokenizer);

    printf("\nEND-TO-END RESULTS: %zu passed, %d failed\n",
           TEST_COUNT - (size_t)failures, failures);

    return failures ? 1 : 0;
}
