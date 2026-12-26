#include "libavutil/huffman.h"
#include "libavutil/map.h"
#include "libavutil/terminal.h"
#include "libavutil/test/huffman.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void get_huffman_code_test() {
    int symbols[256];
    int frequencies[256];
    Map *freq_map = create_map(256);
    size_t len = 0;

    for (int i = 0; i < 100; i++) {
        int symbol = huff_data[i];
        int *frequency = map_get(&symbol, sizeof(int), freq_map);
        if (frequency == NULL) {
            symbols[len] = symbol;
            frequencies[len] = 1;
            map_insert(&symbol, &frequencies[len], sizeof(int), freq_map);
            len++;
        } else {
            (*frequency)++;
        }
    }

    Huffman *huffman = get_huffman_code(symbols, frequencies, len);
    Map *code_map = create_map(len);
    for (int i = 0; i < len; i++) {
        map_insert(&huffman->symbols[i], &huffman->codes[i], sizeof(int), code_map);
    }

    int test_symbols[] = {0, 128, 255, 10, 7, 64};
    uint64_t expected_huff_code[] = {0b0, 0b111, 0b101, 0b100, 0b1101, 0b1100};
    bool test_passed = true;

    for (int i = 0; i < 6; i++) {
        uint64_t *code = map_get(&test_symbols[i], sizeof(int), code_map);

        if (*code != expected_huff_code[i]) {
            test_passed = false;
            break;
        }
    }

    free_huffman(huffman);
    destroy_map(freq_map);
    destroy_map(code_map);

    if (test_passed) {
        printf(CSI_COLOR_GREEN "SUCCESS" CSI_COLOR_RESET ": Get Huffman Code\n");
    } else {
        printf(CSI_COLOR_RED "FAILED" CSI_COLOR_RESET ": Get Huffman Code\n");
    }
}
