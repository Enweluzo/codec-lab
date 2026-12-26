#include "libavutil/huffman.h"
#include "libavutil/log.h"
#include "libavutil/mem.h"
#include "libavutil/tree.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Huffman *get_huffman_code(int *_symbols, int *frequencies, size_t len) {
    int *symbols = malloc(sizeof(int[len]));
    memcpy(symbols, _symbols, sizeof(int[len]));
    int leaf_node_count = len;

    int internal_node_count = leaf_node_count - 1;
    int total_nodes = internal_node_count + leaf_node_count;

    /*
     * Maximum required storage:
     * - slot_arena: tree slots (leaf and internal nodes)
     * - index_map_arena: merged index maps
     * - node_value_arena: internal node values
     *   (leaf nodes use freq_map directly)
     */
    Arena *slot_arena = create_arena(sizeof(TreeSlot[total_nodes]));

    Arena *index_map_arena =
        create_arena(sizeof(int[internal_node_count * leaf_node_count]));

    Arena *node_value_arena = create_arena(sizeof(int[internal_node_count]));

    if (slot_arena == NULL || index_map_arena == NULL || node_value_arena == NULL) {
        log_oom();
        abort();
    }

    /*
     * Nodes at the current level being combined into parents.
     */
    TreeSlot **unmerged_node = malloc(sizeof(TreeSlot *) * leaf_node_count);
    int unmerged_node_len = leaf_node_count;

    for (int index = 0, unmerged_node_i = 0; index < leaf_node_count; ++index) {
        int symbol = symbols[index];
        int frequency = frequencies[index];
        if (frequency == 0) {
            continue;
        }

        TreeSlot *leaf = arena_alloc(slot_arena, sizeof(TreeSlot));
        if (leaf == NULL) {
            log_oom();
            abort();
        }

        leaf->type = TREE_LEAF;
        leaf->leaf.index = symbol;
        leaf->leaf.value = &frequencies[index];
        unmerged_node[unmerged_node_i++] = leaf;
    }

    TreeSlot *root_node;

    while (unmerged_node_len > 1) {
        // Find the two nodes with the lowest frequencies.
        TreeSlot *nodes_to_merge[2] = {NULL, NULL};
        int nodes_to_merge_indices[2] = {-1, -1};

        for (int i = 0; i < unmerged_node_len; ++i) {
            TreeSlot *candidate = unmerged_node[i];
            int candidate_frequency = *(int *)tree_slot_value(candidate);

            int lowest_frequency = nodes_to_merge[0] != NULL
                                       ? *(int *)tree_slot_value(nodes_to_merge[0])
                                       : INT_MAX;

            int second_lowest_frequency = nodes_to_merge[1] != NULL
                                              ? *(int *)tree_slot_value(nodes_to_merge[1])
                                              : INT_MAX;

            if (candidate_frequency < lowest_frequency) {
                nodes_to_merge[1] = nodes_to_merge[0];
                nodes_to_merge_indices[1] = nodes_to_merge_indices[0];

                nodes_to_merge[0] = candidate;
                nodes_to_merge_indices[0] = i;
            } else if (candidate_frequency < second_lowest_frequency) {
                nodes_to_merge[1] = candidate;
                nodes_to_merge_indices[1] = i;
            }
        }

        // Build an index map for each child of the new parent.
        int *child_index_maps[2] = {NULL, NULL};
        int child_index_map_lengths[2] = {0, 0};

        for (int child = 0; child < 2; ++child) {
            TreeSlot *child_slot = nodes_to_merge[child];

            if (child_slot->type == TREE_LEAF) {
                child_index_map_lengths[child] = 1;

                child_index_maps[child] = arena_alloc(index_map_arena, sizeof(int));
                assert(child_index_maps[child] != NULL);

                child_index_maps[child][0] = child_slot->leaf.index;
            } else {
                int left_map_length = child_slot->node.index_map_len[0];
                int right_map_length = child_slot->node.index_map_len[1];

                child_index_map_lengths[child] = left_map_length + right_map_length;

                child_index_maps[child] = arena_alloc(
                    index_map_arena, sizeof(int) * child_index_map_lengths[child]
                );
                assert(child_index_maps[child] != NULL);

                memcpy(
                    child_index_maps[child],
                    child_slot->node.index_map[0],
                    sizeof(int) * left_map_length
                );

                memcpy(
                    child_index_maps[child] + left_map_length,
                    child_slot->node.index_map[1],
                    sizeof(int) * right_map_length
                );
            }
        }

        // Create the parent node.
        TreeSlot *parent_slot = arena_alloc(slot_arena, sizeof(*parent_slot));
        assert(parent_slot != NULL);

        parent_slot->type = TREE_NODE;

        memcpy(parent_slot->node.slot, nodes_to_merge, sizeof(nodes_to_merge));

        memcpy(parent_slot->node.index_map, child_index_maps, sizeof(child_index_maps));

        memcpy(
            parent_slot->node.index_map_len,
            child_index_map_lengths,
            sizeof(child_index_map_lengths)
        );

        int left_frequency = *(int *)tree_slot_value(nodes_to_merge[0]);
        int right_frequency = *(int *)tree_slot_value(nodes_to_merge[1]);

        int *parent_frequency = arena_alloc(node_value_arena, sizeof(*parent_frequency));
        assert(parent_frequency != NULL);

        *parent_frequency = left_frequency + right_frequency;
        parent_slot->node.value = parent_frequency;

        // Replace the first selected node with its parent.
        int first_index = nodes_to_merge_indices[0];
        int second_index = nodes_to_merge_indices[1];

        unmerged_node[first_index] = parent_slot;

        // Remove the second selected node, preserving the remaining order.
        memmove(
            &unmerged_node[second_index],
            &unmerged_node[second_index + 1],
            sizeof(*unmerged_node) * (unmerged_node_len - second_index - 1)
        );

        --unmerged_node_len;

        if (unmerged_node_len == 1) {
            root_node = parent_slot;
        }
    }

    uint64_t *codes = calloc(leaf_node_count, sizeof(uint64_t));

    for (int symbol_i = 0; symbol_i < leaf_node_count; ++symbol_i) {
        int symbol = symbols[symbol_i];
        Path *path = find_path(symbol, root_node);
        if (path == NULL) {
            continue;
        }

        for (int i = 0; i < path->length; ++i) {
            codes[symbol_i] <<= 1;
            if (path->steps[i] == RIGHT) {
                codes[symbol_i] |= 0b1;
            }
        }

        free_path(path);
    }

    arena_free(node_value_arena);
    arena_free(index_map_arena);
    arena_free(slot_arena);
    free(unmerged_node);
    Huffman *huffman = malloc(sizeof(Huffman));
    huffman->codes = codes;
    huffman->symbols = symbols;
    huffman->length = leaf_node_count;

    return huffman;
}

void free_huffman(Huffman *huffman) {
    free(huffman->codes);
    free(huffman->symbols);
    free(huffman);
}
