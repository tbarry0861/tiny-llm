#include "byte_unicode.h"

#include <stddef.h>
#include <stdint.h>
#include "byte_unicode.h"

uint32_t byte_to_unicode(uint8_t byte)
{
    uint32_t value = byte;
    uint32_t extra = 0;

    /*
     * Bytes retained at their original code points:
     * ! through ~
     * ¡ through ¬
     * ® through ÿ
     */

    if ((value >= 33 && value <= 126) ||
        (value >= 161 && value <= 172) ||
        (value >= 174 && value <= 255)) {
        return value;
    }

    /*
     * All remaining bytes are assigned sequentially
     * beginning at Unicode code point 256.
     */

    for (uint32_t i = 0; i < value; i++) {
        if (!((i >= 33 && i <= 126) ||
              (i >= 161 && i <= 172) ||
              (i >= 174 && i <= 255))) {
            extra++;
        }
    }

    return 256 + extra;
}

int unicode_to_byte(uint32_t codepoint)
{
    for (uint32_t byte = 0; byte <= 255; byte++) {
        if (byte_to_unicode((uint8_t)byte) == codepoint) {
            return (int)byte;
        }
    }

    return -1;
}

/*
 * Encode a Unicode code point as UTF-8.
 * GPT-2 byte mappings require at most two bytes.
 */
static size_t encode_utf8(uint32_t cp, uint8_t *output)
{
    if (cp <= 0x7F) {
        output[0] = (uint8_t)cp;
        return 1;
    }

    output[0] = (uint8_t)(0xC0 | (cp >> 6));
    output[1] = (uint8_t)(0x80 | (cp & 0x3F));

    return 2;
}

int byte_unicode_encode(
    const uint8_t *input,
    size_t input_length,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_length)
{
    if (!output_length ||
        (!input && input_length > 0) ||
        (!output && output_capacity > 0))
        return -1;

    *output_length = 0;

    for (size_t i = 0; i < input_length; i++) {
        uint32_t cp = byte_to_unicode(input[i]);

        size_t needed = (cp <= 0x7F) ? 1 : 2;

        if (needed > output_capacity - *output_length)
            return -1;

        *output_length += encode_utf8(
            cp,
            output + *output_length
        );
    }

    return 0;
}

int byte_unicode_decode(
    const uint8_t *input,
    size_t input_length,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_length)
{
    if (!output_length ||
        (!input && input_length > 0) ||
        (!output && output_capacity > 0))
        return -1;

    *output_length = 0;

    size_t i = 0;

    while (i < input_length) {
        uint32_t cp;
        uint8_t first = input[i++];

        if (first <= 0x7F) {
            cp = first;
        }
        else if (first >= 0xC2 && first <= 0xDF) {
            if (i >= input_length)
                return -1;

            uint8_t second = input[i++];

            if ((second & 0xC0) != 0x80)
                return -1;

            cp = ((uint32_t)(first & 0x1F) << 6) |
                 (uint32_t)(second & 0x3F);
        }
        else {
            return -1;
        }

        int byte = unicode_to_byte(cp);

        if (byte < 0 || *output_length >= output_capacity)
            return -1;

        output[(*output_length)++] = (uint8_t)byte;
    }

    return 0;
}