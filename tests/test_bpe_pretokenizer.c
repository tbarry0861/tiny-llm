
#define PCRE2_CODE_UNIT_WIDTH 8

#include <stdio.h>
#include <string.h>
#include <pcre2.h>
#include "byte_unicode.h"

static const char *pattern =
    "(?:'s|'t|'re|'ve|'m|'ll|'d)"
    "| ?\\p{L}+"
    "| ?\\p{N}+"
    "| ?[^\\s\\p{L}\\p{N}]+"
    "|\\s*[\\r\\n]+"
    "|\\s+(?!\\S)"
    "|\\s+";

static const char *samples[] = {
    "Hello, Transformer!",
    "Romeo, oh Romeo, wherefore art thou?",
    "  leading and trailing spaces  ",
    "To be, or not to be.",
    "HELLO hello HeLLo",
    "Line one.\nLine two.\n",
    "12345 -- punctuation?!",
    "can't we'll they're",
    "Hello123world",
    "caf\u00e9",
    "\u4e2d\u6587",
    "\xf0\x9f\x98\x80",
    "DON'Thello"
};

static void print_match(
    const char *text,
    PCRE2_SIZE start,
    PCRE2_SIZE end)
{
    const uint8_t *segment =
        (const uint8_t *)(text + start);

    size_t segment_length = (size_t)(end - start);

    uint8_t mapped[4096];
    size_t mapped_length = 0;

    printf("  [%zu,%zu] ",
           (size_t)start, (size_t)end);

    if (byte_unicode_encode(
            segment,
            segment_length,
            mapped,
            sizeof(mapped),
            &mapped_length) != 0) {
        puts("BYTE-UNICODE ENCODE FAILED");
        return;
    }

    printf("%.*s\n",
           (int)mapped_length,
           (const char *)mapped);
}

int main(void)
{
    int error_code;
    PCRE2_SIZE error_offset;

    pcre2_code *regex = pcre2_compile(
        (PCRE2_SPTR)pattern,
        PCRE2_ZERO_TERMINATED,
        PCRE2_UTF | PCRE2_UCP,
        &error_code,
        &error_offset,
        NULL
    );

    if (!regex) {
        printf("Regex compilation failed at offset %zu\n",
               (size_t)error_offset);
        return 1;
    }

    pcre2_match_data *match_data =
        pcre2_match_data_create_from_pattern(regex, NULL);

    if (!match_data) {
        pcre2_code_free(regex);
        return 1;
    }

    size_t sample_count =
        sizeof(samples) / sizeof(samples[0]);

    for (size_t s = 0; s < sample_count; s++) {
        const char *text = samples[s];
        size_t length = strlen(text);
        PCRE2_SIZE offset = 0;

        printf("\nInput: %s\n", text);

        while (offset < length) {
            int rc = pcre2_match(
                regex,
                (PCRE2_SPTR)text,
                length,
                offset,
                0,
                match_data,
                NULL
            );

            if (rc < 0) {
                printf("  Match failed: %d at offset %zu\n",
                       rc, (size_t)offset);
                break;
            }

            PCRE2_SIZE *ovector =
                pcre2_get_ovector_pointer(match_data);

            PCRE2_SIZE start = ovector[0];
            PCRE2_SIZE end = ovector[1];

            if (end <= offset) {
                printf("  ERROR: no forward progress\n");
                break;
            }

            print_match(text, start, end);
            offset = end;
        }
    }

    pcre2_match_data_free(match_data);
    pcre2_code_free(regex);

    return 0;
}
