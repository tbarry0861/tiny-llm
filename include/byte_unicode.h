#ifndef BYTE_UNICODE_H
#define BYTE_UNICODE_H

#include <stdint.h>
#include <stddef.h>


uint32_t byte_to_unicode(uint8_t byte);
int unicode_to_byte(uint32_t codepoint);

int byte_unicode_encode(
    const uint8_t *input,
    size_t input_length,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_length
);

int byte_unicode_decode(
    const uint8_t *input,
    size_t input_length,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_length
);

#endif