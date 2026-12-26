#ifndef AV_HUFFMAN_H
#define AV_HUFFMAN_H
#include <stddef.h>
#include <stdint.h>

// The codes are symbols are in parallel arrays
typedef struct {
    uint64_t *codes;
    int *symbols;
    int length;
} Huffman;

extern Huffman *get_huffman_code(int *symbols, int *frequencies, size_t len);
extern void free_huffman(Huffman *huffman);

#endif
