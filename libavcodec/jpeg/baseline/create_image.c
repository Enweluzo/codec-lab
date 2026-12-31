#include "libavcodec/jpeg/baseline/_baseline.h"
#include "libavcodec/jpeg/jpeg.h"
#include "libavutil/frame.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

void jpeg_baseline_quantize(AVFrame *frame, JpegContext *jpeg_ctx) {
    switch (frame->format) {
            // INFO supported format for jpeg_quantize
        case AV_PIX_FMT_YUV444P16:
        case AV_PIX_FMT_YUV422P16:
        case AV_PIX_FMT_YUV420P16:
            break;
            // INFO end of list of supported format for jpeg_quantize

            // INFO not supported
        default:
            return;
    }

    unsigned height = frame->processing_res.height;
    unsigned width = frame->processing_res.width;
    unsigned crop_top = frame->crop_top;
    unsigned crop_left = frame->crop_left;
    const int byte_per_component = 2;

    for (int plane_index = 0; plane_index < frame->plane_count; plane_index++) {
        bool is_luma = plane_index == 0;
        const float *quant_table =
            is_luma ? jpeg_ctx->quant_luminance_f : jpeg_ctx->quant_chrominance_f;

        for (int block_y = crop_top; block_y < height; block_y += 8) {
            uint64_t block_row_offset = block_y * frame->row_stride[plane_index];

            for (int block_x = crop_left; block_x < width; block_x += 8) {
                uint64_t block_byte_offset =
                    block_row_offset + block_x * byte_per_component;

                uint8_t *block_data = block_byte_offset + frame->data[plane_index];

                __asm__ volatile(
                    "xor rcx, rcx\n\t"
                    "1:\n\t"

                    // Expand the 16 bit integers to 32 bit and place them in the
                    // xmm0 and xmm1 registers
                    "movdqu xmm2, [ %[block_data] ]\n\t"
                    "pmovsxwd xmm0, xmm2\n\t"
                    "psrldq xmm2, 8\n\t"
                    "pmovsxwd xmm1, xmm2\n\t"

                    // Convert the 32 bit integers to a single precision float and
                    // place them in the xmm2 and xmm3 register
                    "cvtdq2ps xmm2, xmm0\n\t"
                    "cvtdq2ps xmm3, xmm1\n\t"

                    // Move quantization table into xmm0 and xmm1 registers
                    "movdqu xmm0, [ %[quant_table] ]\n\t"
                    "movdqu xmm1, [ %[quant_table] + 16]\n\t"

                    // Divide the block data by the quantization table & convert the
                    // resulting float back into packed integers
                    "divps xmm2, xmm0\n\t"
                    "divps xmm3, xmm1\n\t"
                    "cvtps2dq xmm0, xmm2\n\t"
                    "cvtps2dq xmm1, xmm3\n\t"

                    // Contract the 32 bit integers in xmm0 and xmm1 and place them in
                    // xmm0
                    "packssdw xmm0, xmm1\n\t"

                    "movdqu [ %[block_data] ], xmm0\n\t"

                    "add %[quant_table], 32\n\t"
                    "add %[block_data], %[blockd_row_stride]\n\t"

                    "inc rcx\n\t"
                    "cmp rcx, 8\n\t"
                    "jnz 1b\n\t"
                    :
                    : [blockd_row_stride] "r"((uint64_t)frame->row_stride[plane_index]),
                      [block_data] "r"(block_data),
                      [quant_table] "r"(quant_table)
                    : "rcx", "xmm0", "xmm1", "xmm2", "xmm3", "memory"
                );
            }
        }
    }
}

void jpeg_baseline_zigzag(AVFrame *frame) {
    unsigned height = frame->processing_res.height;
    unsigned width = frame->processing_res.width;
    unsigned crop_top = frame->crop_top;
    unsigned crop_left = frame->crop_left;
    const unsigned byte_per_component = 2;

    for (int plane_index = 0; plane_index < frame->plane_count; plane_index++) {
        for (int block_y = crop_top; block_y < height; block_y += 8) {
            uint64_t block_row_offset = block_y * frame->row_stride[plane_index];

            for (int block_x = crop_left; block_x < width; block_x += 8) {
                // copy of the original block ordering
                int16_t block_copy[64];
                for (int y = 0; y < 8; y++) {
                    int row_offset = (block_y + y) * frame->row_stride[plane_index];
                    int16_t *row_data = (void *)&frame->data[plane_index][row_offset];

                    memcpy(&block_copy[y * 8], row_data, sizeof(int16_t) * 8);
                }

                for (int y = 0; y < 8; y++) {
                    int row_offset = (block_y + y) * frame->row_stride[plane_index];

                    for (int x = 0; x < 8; x++) {
                        int byte_offset = row_offset + (block_x + x) * byte_per_component;

                        int linear_index = y * 8 + x;

                        int16_t *dest = (void *)&frame->data[plane_index][byte_offset];

                        int src_linear_index = jpeg_zigzag_order[linear_index];
                        int16_t src = block_copy[src_linear_index];

                        *dest = src;
                    }
                }
            }
        }
    }
}
