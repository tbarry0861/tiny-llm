#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "tokenizer_bpe.h"
#include "cJSON.h"

typedef struct {
    char *left;
    char *right;
} BPEMerge;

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

size_t bpe_tokenizer_vocab_size(const BPETokenizer *tokenizer)
{
    return tokenizer ? tokenizer->vocab_size : 0;
}

size_t bpe_tokenizer_merge_count(const BPETokenizer *tokenizer)
{
    return tokenizer ? tokenizer->merge_count : 0;
}