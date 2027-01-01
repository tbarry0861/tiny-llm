#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "tokenizer_bpe.h"
#include "cJSON.h"

#define PCRE2_CODE_UNIT_WIDTH 8

#include <pcre2.h>
#include "byte_unicode.h"

typedef struct {
    char *left;
    char *right;
} BPEMerge;

static const char *bpe_pretokenizer_pattern =
    "(?:'s|'t|'re|'ve|'m|'ll|'d)"
    "| ?\\p{L}+"
    "| ?\\p{N}+"
    "| ?[^\\s\\p{L}\\p{N}]+"
    "|\\s*[\\r\\n]+"
    "|\\s+(?!\\S)"
    "|\\s+";

struct BPETokenizer {
    size_t vocab_size;
    char **tokens;

    size_t merge_count;
    BPEMerge *merges;
};

static char *read_file(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }

    long size = ftell(file);
    if (size < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }

    char *buffer = malloc((size_t)size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    size_t count = fread(buffer, 1, (size_t)size, file);
    fclose(file);

    if (count != (size_t)size) {
        free(buffer);
        return NULL;
    }

    buffer[count] = '\0';
    return buffer;
}

static char *copy_string(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = malloc(length);

    if (copy)
        memcpy(copy, text, length);

    return copy;
}

static int load_merges(
    BPETokenizer *tokenizer,
    const char *directory
)
{
    char path[1024];

    int length = snprintf(
        path, sizeof(path), "%s/merges.txt", directory
    );

    if (length < 0 || (size_t)length >= sizeof(path))
        return 0;

    char *buffer = read_file(path);
    if (!buffer)
        return 0;

    char *cursor = buffer;
    char *newline = strchr(cursor, '\n');

    if (!newline) {
        free(buffer);
        return 0;
    }

    *newline = '\0';

    if (strcmp(cursor, "#version: 0.2") != 0) {
        free(buffer);
        return 0;
    }

    cursor = newline + 1;

    while (*cursor) {
        char *line = cursor;
        newline = strchr(cursor, '\n');

        if (newline) {
            *newline = '\0';
            cursor = newline + 1;
        } else {
            cursor += strlen(cursor);
        }

        size_t line_length = strlen(line);

        if (line_length > 0 && line[line_length - 1] == '\r')
            line[--line_length] = '\0';

        if (line_length == 0) {
            free(buffer);
            return 0;
        }

        char *separator = strchr(line, ' ');

        if (!separator ||
            separator == line ||
            separator[1] == '\0' ||
            strchr(separator + 1, ' ')) {
            free(buffer);
            return 0;
        }

        *separator = '\0';

        BPEMerge *new_merges = realloc(
            tokenizer->merges,
            (tokenizer->merge_count + 1) * sizeof(BPEMerge)
        );

        if (!new_merges) {
            free(buffer);
            return 0;
        }

        tokenizer->merges = new_merges;

        BPEMerge *merge =
            &tokenizer->merges[tokenizer->merge_count];

        merge->left = copy_string(line);
        merge->right = copy_string(separator + 1);

        if (!merge->left || !merge->right) {
            free(merge->left);
            free(merge->right);
            merge->left = NULL;
            merge->right = NULL;
            free(buffer);
            return 0;
        }

        tokenizer->merge_count++;
    }

    free(buffer);

    return tokenizer->merge_count > 0;
}



void bpe_tokenizer_free(BPETokenizer *tokenizer)
{
    if (!tokenizer)
        return;

    if (tokenizer->tokens) {
        for (size_t i = 0; i < tokenizer->vocab_size; i++)
            free(tokenizer->tokens[i]);

        free(tokenizer->tokens);
    }
    for (size_t i = 0; i < tokenizer->merge_count; i++) {
        free(tokenizer->merges[i].left);
        free(tokenizer->merges[i].right);
    }
    free(tokenizer->merges);
    free(tokenizer);
}

BPETokenizer *bpe_tokenizer_load(const char *directory)
{
    if (!directory)
        return NULL;

    char path[1024];

    int length = snprintf(
        path, sizeof(path), "%s/vocab.json", directory
    );

    if (length < 0 || (size_t)length >= sizeof(path))
        return NULL;

    char *buffer = read_file(path);
    if (!buffer)
        return NULL;

    cJSON *root = cJSON_Parse(buffer);
    free(buffer);

    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return NULL;
    }

    int count = cJSON_GetArraySize(root);
    if (count <= 0) {
        cJSON_Delete(root);
        return NULL;
    }

    BPETokenizer *tokenizer = calloc(1, sizeof(*tokenizer));
    if (!tokenizer) {
        cJSON_Delete(root);
        return NULL;
    }

    tokenizer->vocab_size = (size_t)count;
    tokenizer->tokens = calloc(
        tokenizer->vocab_size, sizeof(*tokenizer->tokens)
    );

    if (!tokenizer->tokens) {
        cJSON_Delete(root);
        bpe_tokenizer_free(tokenizer);
        return NULL;
    }

    cJSON *entry = NULL;

    cJSON_ArrayForEach(entry, root) {
        if (!cJSON_IsNumber(entry) ||
            !entry->string ||
            entry->valueint < 0 ||
            entry->valueint >= count ||
            (double)entry->valueint != entry->valuedouble) {
            cJSON_Delete(root);
            bpe_tokenizer_free(tokenizer);
            return NULL;
        }

        size_t id = (size_t)entry->valueint;

        if (tokenizer->tokens[id]) {
            cJSON_Delete(root);
            bpe_tokenizer_free(tokenizer);
            return NULL;
        }

        tokenizer->tokens[id] = strdup(entry->string);

        if (!tokenizer->tokens[id]) {
            cJSON_Delete(root);
            bpe_tokenizer_free(tokenizer);
            return NULL;
        }
    }

    cJSON_Delete(root);

    for (size_t i = 0; i < tokenizer->vocab_size; i++) {
        if (!tokenizer->tokens[i]) {
            bpe_tokenizer_free(tokenizer);
            return NULL;
        }
    }
    if (!load_merges(tokenizer, directory)) {
        bpe_tokenizer_free(tokenizer);
        return NULL;
    }
    return tokenizer;
}

static int find_token_id(
    const BPETokenizer *tokenizer,
    const char *text)
{
    for (size_t i = 0; i < tokenizer->vocab_size; i++) {
        if (strcmp(tokenizer->tokens[i], text) == 0)
            return (int)i;
    }

    return -1;
}

int bpe_tokenizer_encode_segment(
    const BPETokenizer *tokenizer,
    const char *segment,
    int *token_ids,
    size_t capacity)
{
    if (!tokenizer || !segment ||
        (!token_ids && capacity > 0))
        return -1;

    size_t length = strlen(segment);

    if (length == 0)
        return 0;

    /*
     * Start with individual UTF-8 code points.
     * Each GPT-2 byte-Unicode symbol is one code point.
     */
    char **parts = calloc(length + 1, sizeof(char *));
    if (!parts)
        return -1;

    size_t count = 0;
    size_t pos = 0;

    while (pos < length) {
        unsigned char c = (unsigned char)segment[pos];
        size_t width = (c < 0x80) ? 1 :
                       (c < 0xE0) ? 2 :
                       (c < 0xF0) ? 3 : 4;

        if (pos + width > length)
            goto fail;

        parts[count] = malloc(width + 1);
        if (!parts[count])
            goto fail;

        memcpy(parts[count], segment + pos, width);
        parts[count][width] = '\0';

        count++;
        pos += width;
    }

    /*
     * Apply merges in rank order.
     * Repeat until no merge can be applied.
     */
    for (size_t rank = 0; rank < tokenizer->merge_count; rank++) {
        size_t i = 0;

        while (i + 1 < count) {
            if (strcmp(parts[i], tokenizer->merges[rank].left) == 0 &&
                strcmp(parts[i + 1], tokenizer->merges[rank].right) == 0) {

                size_t a = strlen(parts[i]);
                size_t b = strlen(parts[i + 1]);

                char *combined = malloc(a + b + 1);
                if (!combined)
                    goto fail;

                memcpy(combined, parts[i], a);
                memcpy(combined + a, parts[i + 1], b + 1);

                free(parts[i]);
                free(parts[i + 1]);

                parts[i] = combined;

                memmove(
                    &parts[i + 1],
                    &parts[i + 2],
                    (count - i - 2) * sizeof(char *)
                );

                count--;
            }
            else {
                i++;
            }
        }
    }

    if (count > capacity)
        goto fail;

    for (size_t i = 0; i < count; i++) {
        int id = find_token_id(tokenizer, parts[i]);

        if (id < 0)
            goto fail;

        token_ids[i] = id;
    }

    for (size_t i = 0; i < count; i++)
        free(parts[i]);

    free(parts);
    return (int)count;

fail:
    for (size_t i = 0; i < count; i++)
        free(parts[i]);

    free(parts);
    return -1;
}


int bpe_tokenizer_encode(
    const BPETokenizer *tokenizer,
    const char *text,
    int *token_ids,
    size_t capacity)
{
    if (!tokenizer || !text || (!token_ids && capacity > 0))
        return -1;

    size_t text_length = strlen(text);

    if (text_length == 0)
        return 0;

    int error_code;
    PCRE2_SIZE error_offset;

    pcre2_code *regex = pcre2_compile(
        (PCRE2_SPTR)bpe_pretokenizer_pattern,
        PCRE2_ZERO_TERMINATED,
        PCRE2_UTF | PCRE2_UCP,
        &error_code,
        &error_offset,
        NULL
    );

    if (!regex)
        return -1;
    

    pcre2_match_data *match_data =
        pcre2_match_data_create_from_pattern(regex, NULL);

    if (!match_data) {
        pcre2_code_free(regex);
        return -1;
    }

    size_t total_tokens = 0;
    PCRE2_SIZE offset = 0;
    int failed = 0;

    while (offset < text_length) {
        int rc = pcre2_match(
            regex,
            (PCRE2_SPTR)text,
            text_length,
            offset,
            0,
            match_data,
            NULL
        );

        if (rc < 0) {
            failed = 1;
            break;
        }

        PCRE2_SIZE *ovector =
            pcre2_get_ovector_pointer(match_data);

        PCRE2_SIZE start = ovector[0];
        PCRE2_SIZE end = ovector[1];

        if (start != offset || end <= offset) {
            failed = 1;
            break;
        }

        size_t raw_length = (size_t)(end - start);

        if (raw_length > ((size_t)-1 - 1) / 2) {
            failed = 1;
            break;
        }

        size_t mapped_capacity = raw_length * 2 + 1;

        uint8_t *mapped = malloc(mapped_capacity);

        if (!mapped) {
            failed = 1;
            break;
        }

        size_t mapped_length = 0;

        if (byte_unicode_encode(
                (const uint8_t *)(text + start),
                raw_length,
                mapped,
                mapped_capacity,
                &mapped_length) != 0) {
            free(mapped);
            failed = 1;
            break;
        }

        /*
         * byte_unicode_encode produces UTF-8 text.
         * Add a terminator for encode_segment().
         */
        mapped[mapped_length] = '\0';

        if (total_tokens > capacity) {
            free(mapped);
            failed = 1;
            break;
        }

        int *output = token_ids
            ? token_ids + total_tokens
            : NULL;

        int count = bpe_tokenizer_encode_segment(
            tokenizer,
            (const char *)mapped,
            output,
            capacity - total_tokens
        );

        if (count < 0 ||
            total_tokens > INT_MAX ||
            count > INT_MAX - (int)total_tokens) {
            failed = 1;
            break;
        }

        free(mapped);

        total_tokens += (size_t)count;
        offset = end;
    }

    pcre2_match_data_free(match_data);
    pcre2_code_free(regex);

    if (failed)
        return -1;

    return (int)total_tokens;
}


size_t bpe_tokenizer_vocab_size(const BPETokenizer *tokenizer)
{
    return tokenizer ? tokenizer->vocab_size : 0;
}

size_t bpe_tokenizer_merge_count(const BPETokenizer *tokenizer)
{
    return tokenizer ? tokenizer->merge_count : 0;
}