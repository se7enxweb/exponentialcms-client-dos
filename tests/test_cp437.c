/*
 * test_cp437.c - UTF-8 to code page 437 (host only: make TARGET=host test).
 *
 * SPDX-FileCopyrightText: 2026 7x (se7enx.com), Exponential Foundation and 7x
 * SPDX-License-Identifier: MIT OR LGPL-2.1-or-later OR GPL-2.0-or-later
 */
#include <stdio.h>
#include <string.h>

#include "exponential/exp_cp437.h"

int main(void)
{
    char text[64];
    int failures = 0;

    /* German umlauts, the sharp s, a box corner, a Greek pi, an emoji that CP437 lacks */
    strcpy(text, "Gr\xC3\xBC\xC3\x9F" "e aus K\xC3\xB6ln \xE2\x94\x8C \xCF\x80 \xF0\x9F\x98\x80!");
    exp_utf8_to_cp437(text);
    if (strcmp(text, "Gr\x81\xE1" "e aus K\x94ln \xDA \xE3 ?!") != 0) {
        printf("FAIL cp437: got");
        {
            const unsigned char *p;
            for (p = (const unsigned char *) text; *p != 0; p++) {
                printf(" %02X", *p);
            }
        }
        printf("\n");
        failures++;
    }
    /* a broken sequence and plain ASCII */
    strcpy(text, "a\xC3" "b\x80" "c");
    exp_utf8_to_cp437(text);
    if (strcmp(text, "a?b?c") != 0 && strcmp(text, "a?c") != 0) {
        printf("FAIL cp437 broken input: %s\n", text);
        failures++;
    }
    if (failures != 0) {
        return 1;
    }
    printf("PASS UTF-8 to code page 437\n");
    return 0;
}
