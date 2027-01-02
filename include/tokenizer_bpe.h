#ifndef TOKENIZER_BPE_H
#define TOKENIZER_BPE_H

#include <stddef.h>

typedef struct BPETokenizer BPETokenizer;

BPETokenizer *bpe_tokenizer_load(const char *directory);
void bpe_tokenizer_free(BPETokenizer *tokenizer);

size_t bpe_tokenizer_vocab_size(const BPETokenizer *tokenizer);

size_t bpe_tokenizer_merge_count(const BPETokenizer *tokenizer);

size_t bpe_tokenizer_max_token_bytes(const BPETokenizer *tokenizer);

int bpe_tokenizer_encode_segment(
    const BPETokenizer *tokenizer,
    const char *segment,
    int *token_ids,
    size_t capacity
);

int bpe_tokenizer_encode(
    const BPETokenizer *tokenizer,
    const char *text,
    int *token_ids,
    size_t capacity
);

int bpe_tokenizer_decode(
    const BPETokenizer *tokenizer,
    const int *token_ids,
    size_t token_count,
    char *output,
    size_t output_capacity
);

#endif