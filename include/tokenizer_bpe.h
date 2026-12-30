#ifndef TOKENIZER_BPE_H
#define TOKENIZER_BPE_H

#include <stddef.h>

typedef struct BPETokenizer BPETokenizer;

BPETokenizer *bpe_tokenizer_load(const char *directory);
void bpe_tokenizer_free(BPETokenizer *tokenizer);

size_t bpe_tokenizer_vocab_size(const BPETokenizer *tokenizer);

size_t bpe_tokenizer_merge_count(const BPETokenizer *tokenizer);

#endif