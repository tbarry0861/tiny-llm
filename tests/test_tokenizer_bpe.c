#include <stdio.h>
#include "tokenizer_bpe.h"

int main(void)
{
    BPETokenizer *tokenizer =
        bpe_tokenizer_load("model/tokenizer");

    if (!tokenizer) {
        puts("BPE VOCABULARY LOAD FAILED");
        return 1;
    }

    size_t count = bpe_tokenizer_vocab_size(tokenizer);

    printf("Vocabulary entries: %zu\n", count);

    if (count != 1024) {
        puts("BPE VOCABULARY SIZE FAILED");
        bpe_tokenizer_free(tokenizer);
        return 1;
    }

    size_t merges = bpe_tokenizer_merge_count(tokenizer);

    printf("Merge entries: %zu\n", merges);

    if (merges != 768) {
        puts("BPE MERGE COUNT FAILED");
        bpe_tokenizer_free(tokenizer);
        return 1;
    }

    bpe_tokenizer_free(tokenizer);

    puts("BPE LOADER PASS");
    return 0;
}