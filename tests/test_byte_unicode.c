#include <stdio.h>
#include <stdint.h>

#include "byte_unicode.h"

int main(void)
{
    unsigned char seen[512] = {0};

    for (unsigned int byte = 0; byte < 256; byte++) {
        uint32_t codepoint = byte_to_unicode((uint8_t)byte);

        if (codepoint >= sizeof(seen)) {
            printf("FAIL: code point out of range: U+%04X\n",
                   (unsigned int)codepoint);
            return 1;
        }

        if (seen[codepoint]) {
            printf("FAIL: duplicate code point: U+%04X\n",
                   (unsigned int)codepoint);
            return 1;
        }

        seen[codepoint] = 1;

        int recovered = unicode_to_byte(codepoint);

        if (recovered != (int)byte) {
            printf("FAIL: byte 0x%02X recovered as 0x%02X\n",
                   byte, (unsigned int)recovered);
            return 1;
        }
        printf("0x%02X U+%04X\n",recovered,codepoint);
    }

    printf("Forward mappings: 256 PASS\n");
    printf("Reverse mappings: 256 PASS\n");
    printf("Uniqueness:       PASS\n");

    return 0;
}