
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tokenizer_bpe.h"

typedef struct {
    const char *segment;
    const int *expected;
    size_t expected_count;
} BPEFixture;

/* Hello, Transformer! */
static const int ids_hello[]       = {39, 414, 78};
static const int ids_comma[]       = {11};
static const int ids_transformer[] = {761, 81, 890, 962, 76, 272};
static const int ids_exclamation[] = {0};

/* Romeo, oh Romeo, wherefore art thou? */
static const int ids_romeo[]       = {49, 348, 78};
static const int ids_oh[]          = {286, 71};
static const int ids_romeo_space[] = {749, 78};
static const int ids_wherefore[]   = {721, 555};
static const int ids_art[]         = {738};
static const int ids_thou[]        = {343};
static const int ids_question[]    = {30};

/* Leading, repeated and trailing spaces */
static const int ids_space[]       = {220};
static const int ids_leading[]     = {996, 339, 295};
static const int ids_and[]         = {298};
static const int ids_trailing[]    = {256, 351, 421, 295};
static const int ids_spaces[]      = {412, 64, 66, 278};
static const int ids_double_space[] = {220, 220};

/* To be, or not to be. */
static const int ids_to[]          = {396};
static const int ids_be[]          = {304};
static const int ids_or[]          = {529};
static const int ids_not[]         = {321};
static const int ids_to_space[]    = {287};
static const int ids_period[]      = {13};

/* HELLO hello HeLLo */
static const int ids_hello_upper[] = {39, 692, 521};
static const int ids_hello_lower[] = {292, 273, 78};
static const int ids_hello_mixed[] = {489, 68, 43, 43, 78};

/* Line one. newline Line two. newline */
static const int ids_line[]        = {43, 460};
static const int ids_one[]         = {567};
static const int ids_newline[]     = {198};
static const int ids_two[]         = {785, 78};

/* 12345 -- punctuation?! */
static const int ids_digits[]      = {16, 17, 18, 19, 20};
static const int ids_dash[]        = {520};
static const int ids_punctuation[] = {288, 537, 423, 84, 771};
static const int ids_question_exclamation[] = {30, 0};

/* can't we'll they're */
static const int ids_can[]         = {66, 300};
static const int ids_t[]           = {668};
static const int ids_we[]          = {331};
static const int ids_ll[]          = {457};
static const int ids_they[]        = {519};
static const int ids_re[]          = {6, 264};

/* Hello123world */
static const int ids_one_two_three[] = {16, 17, 18};
static const int ids_world[]       = {86, 270, 312};

/* Unicode byte-mapped segments */
static const int ids_cafe[]        = {66, 64, 69, 127, 102};
static const int ids_chinese[]     = {160, 116, 255, 162, 244, 229};
static const int ids_emoji[]       = {172, 253, 246, 222};

static const BPEFixture fixtures[] = {
    {"Hello", ids_hello, 3},
    {",", ids_comma, 1},
    {"ĠTransformer", ids_transformer, 6},
    {"!", ids_exclamation, 1},

    {"Romeo", ids_romeo, 3},
    {",", ids_comma, 1},
    {"Ġoh", ids_oh, 2},
    {"ĠRomeo", ids_romeo_space, 2},
    {",", ids_comma, 1},
    {"Ġwherefore", ids_wherefore, 2},
    {"Ġart", ids_art, 1},
    {"Ġthou", ids_thou, 1},
    {"?", ids_question, 1},

    {"Ġ", ids_space, 1},
    {"Ġleading", ids_leading, 3},
    {"Ġand", ids_and, 1},
    {"Ġtrailing", ids_trailing, 4},
    {"Ġspaces", ids_spaces, 4},
    {"ĠĠ", ids_double_space, 2},

    {"To", ids_to, 1},
    {"Ġbe", ids_be, 1},
    {",", ids_comma, 1},
    {"Ġor", ids_or, 1},
    {"Ġnot", ids_not, 1},
    {"Ġto", ids_to_space, 1},
    {"Ġbe", ids_be, 1},
    {".", ids_period, 1},

    {"HELLO", ids_hello_upper, 3},
    {"Ġhello", ids_hello_lower, 3},
    {"ĠHeLLo", ids_hello_mixed, 5},

    {"Line", ids_line, 2},
    {"Ġone", ids_one, 1},
    {".", ids_period, 1},
    {"Ċ", ids_newline, 1},
    {"Line", ids_line, 2},
    {"Ġtwo", ids_two, 2},
    {".", ids_period, 1},
    {"Ċ", ids_newline, 1},

    {"12345", ids_digits, 5},
    {"Ġ", ids_space, 1},
    {"--", ids_dash, 1},
    {"Ġpunctuation", ids_punctuation, 5},
    {"?!", ids_question_exclamation, 2},

    {"can", ids_can, 2},
    {"'t", ids_t, 1},
    {"Ġwe", ids_we, 1},
    {"'ll", ids_ll, 1},
    {"Ġthey", ids_they, 1},
    {"'re", ids_re, 2},

    {"Hello", ids_hello, 3},
    {"123", ids_one_two_three, 3},
    {"world", ids_world, 3},

    {"cafÃ©", ids_cafe, 5},
    {"ä¸Ńæĸĩ", ids_chinese, 6},
    {"ðŁĺĢ", ids_emoji, 4}
};

#define FIXTURE_COUNT (sizeof(fixtures) / sizeof(fixtures[0]))
#define MAX_TOKENS 32

static int run_fixture(
    const BPETokenizer *tokenizer,
    const BPEFixture *fixture,
    size_t fixture_number)
{
    int actual[MAX_TOKENS] = {0};

    int count = bpe_tokenizer_encode_segment(
        tokenizer,
        fixture->segment,
        actual,
        MAX_TOKENS
    );

    if (count < 0) {
        printf("FAIL [%zu] '%s': encoder returned error\n",
               fixture_number, fixture->segment);
        return 1;
    }

    int failed = ((size_t)count != fixture->expected_count);

    if (!failed) {
        for (int i = 0; i < count; i++) {
            if (actual[i] != fixture->expected[i]) {
                failed = 1;
                break;
            }
        }
    }

    if (failed) {
        printf("\nFAIL [%zu] Segment: '%s'\n", 
               fixture_number, fixture->segment);

        printf("  Expected (%zu):", fixture->expected_count);
        for (size_t i = 0; i < fixture->expected_count; i++)
            printf(" %d", fixture->expected[i]);

        printf("\n  Actual   (%d):", count);
        for (int i = 0; i < count; i++)
            printf(" %d", actual[i]);

        printf("\n");
        return 1;
    }

    return 0;
}

int main(void)
{
    BPETokenizer *tokenizer = bpe_tokenizer_load("model/tokenizer");

    if (!tokenizer) {
        fprintf(stderr, "FAIL: could not load BPE tokenizer\n");
        return 1;
    }

    printf("Vocabulary size: %zu\n", 
           bpe_tokenizer_vocab_size(tokenizer));
    printf("Merge count:     %zu\n", 
           bpe_tokenizer_merge_count(tokenizer));
    printf("Fixtures:        %zu\n\n", FIXTURE_COUNT);

    int failures = 0;

    for (size_t i = 0; i < FIXTURE_COUNT; i++) {
        failures += run_fixture(tokenizer, &fixtures[i], i + 1);
    }

    bpe_tokenizer_free(tokenizer);

    printf("\nBPE MERGE RESULTS: %zu passed, %d failed\n",
           FIXTURE_COUNT - (size_t)failures, failures);

    if (failures == 0) {
        puts("BPE MERGE FIXTURES PASS");
        return 0;
    }

    puts("BPE MERGE FIXTURES FAIL");
    return 1;
}
