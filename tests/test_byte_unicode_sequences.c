#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "byte_unicode.h"

int main(void)
{
    const uint8_t original[] = {
        'c', 'a', 'f', 0xC3, 0xA9
    };

    uint8_t encoded[32];
    uint8_t decoded[32];

    size_t encoded_length = 0;
    size_t decoded_length = 0;

    if (byte_unicode_encode(
            original, sizeof(original),
            encoded, sizeof(encoded),
            &encoded_length) != 0) {
        puts("ENCODE FAILED");
        return 1;
    }

    printf("Original bytes: %zu\n", sizeof(original));
    printf("Encoded bytes:  %zu\n", encoded_length);

    printf("Encoded: ");
    for (size_t i = 0; i < encoded_length; i++)
        printf("%02X ", encoded[i]);
    putchar('\n');

    if (byte_unicode_decode(
            encoded, encoded_length,
            decoded, sizeof(decoded),
            &decoded_length) != 0) {
        puts("DECODE FAILED");
        return 1;
    }

    if (decoded_length != sizeof(original) ||
        memcmp(original, decoded, sizeof(original)) != 0) {
        puts("ROUND TRIP FAILED");
        return 1;
    }

        /*
     * Test every possible byte value, including embedded NUL.
     */
    uint8_t all_bytes[256];
    uint8_t all_encoded[512];
    uint8_t all_decoded[256];

    for (size_t i = 0; i < 256; i++)
        all_bytes[i] = (uint8_t)i;

    size_t all_encoded_length = 0;
    size_t all_decoded_length = 0;

    if (byte_unicode_encode(
            all_bytes, sizeof(all_bytes),
            all_encoded, sizeof(all_encoded),
            &all_encoded_length) != 0) {
        puts("ALL-BYTE ENCODE FAILED");
        return 1;
    }

    if (byte_unicode_decode(
            all_encoded, all_encoded_length,
            all_decoded, sizeof(all_decoded),
            &all_decoded_length) != 0) {
        puts("ALL-BYTE DECODE FAILED");
        return 1;
    }

    if (all_decoded_length != sizeof(all_bytes) ||
        memcmp(all_bytes, all_decoded, sizeof(all_bytes)) != 0) {
        puts("ALL-BYTE ROUND TRIP FAILED");
        return 1;
    }

    printf("All-byte encoded length: %zu\n", all_encoded_length);
    puts("ALL-256-BYTE ROUND TRIP PASS");

    puts("ROUND TRIP PASS");
    return 0;
}