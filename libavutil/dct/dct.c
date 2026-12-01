#include "dct.h"
#include "libavutil/dct/pattern.h"
#include "libavutil/frame.h"
#include <assert.h>
#include <stdint.h>

typedef int8_t v_int8_t __attribute__((vector_size(64)));

AVFrame *dct_8(AVFrame *frame) {

  AVFrame *dct_frame =
      av_frame_alloc(frame->display_res.width, frame->display_res.height,
                     frame->format, sizeof(uint16_t));
  dct_frame->processing_res = frame->processing_res;
  dct_frame->crop_left = frame->crop_left;
  dct_frame->crop_right = frame->crop_right;
  dct_frame->crop_top = frame->crop_top;
  dct_frame->crop_bottom = frame->crop_bottom;

  bool sampling = frame->format == AV_PIX_FMT_YUV420P ||
                  frame->format == AV_PIX_FMT_YUV422P;

  for (int plane_index = 0; plane_index < frame->plane_count; ++plane_index) {

    // Display region
    unsigned display_width =
        frame->display_res.width - frame->crop_left - frame->crop_right;
    unsigned display_height =
        frame->display_res.height - frame->crop_top - frame->crop_bottom;

    unsigned width = frame->processing_res.width;
    unsigned height = frame->processing_res.width;

    unsigned crop_top = frame->crop_top;
    unsigned crop_left = frame->crop_left; // Always 0 or a multiple of 2

    if (sampling && plane_index != 0) {
      width /= 2;
      crop_left /= 2;
      if (frame->format == AV_PIX_FMT_YUV420P) {
        height /= 2;
        crop_top /= 2;
      }
    }

    for (int block_y = crop_top; block_y < height; block_y += 8) {
      uint64_t block_row_offset = block_y * frame->row_stride[plane_index];

      for (int block_x = crop_left; block_x < width; block_x += 8) {
        uint64_t block_offset =
            block_row_offset + block_x * frame->byte_per_component;

        uint8_t *block_data = block_offset + frame->data[plane_index];
        uint8_t level_shift[8] = {[0 ... 7] = 128};
        int8_t level_shifted_block[64];
        __asm__ volatile(
            // Level shift
            "movq xmm0, [ %[level_shift] ]\n\t"

            "xor rcx, rcx\n\t"
            "1:\n\t"

            "movq xmm1, [ %[block_data] ]\n\t"
            "psubb xmm1, xmm0\n\t"
            "add %[block_data], %[row_stride]\n\t"
            "movq [ %[level_shifted_block] ], xmm1\n\t"
            "add %[level_shifted_block], 8\n\t" // increment the pointer to
                                                // level_shifted_block
            "inc rcx\n\t"                       // increment the counter

            "cmp rcx, 8\n\t"
            "jnz 1b\n\t"

            :
            : [row_stride] "r"((uint64_t)frame->row_stride[plane_index]),
              [level_shift] "r"(level_shift), [block_data] "r"(block_data),
              [level_shifted_block] "r"(level_shifted_block)

            : "rcx", "xmm0", "xmm1", "memory");

        for (int v = 0; v < 8; v++) {
          unsigned coefficient_row_offset = 8 * v;
          for (int u = 0; u < 8; u++) {
            v_int32_t weighted_samples = {0};
            for (int i = 0; i < 64; i++) {
              weighted_samples[i] = level_shifted_block[i];
            }

            v_int32_t dct_pattern =
                pattern_8[v][u]; // has been fixed point scaled by 2^16
            weighted_samples *= dct_pattern;

            int64_t coef = 0;
            for (int i = 0; i < 64; i++) {
              coef += weighted_samples[i];
            }

            if (u == 0 && v == 0) {
              coef = C_0 * coef;
            } else if (u == 0 || v == 0) {
              coef = C_1 * coef;
            } else {
              coef = C_2 * coef;
            }
            coef = (coef + (1ULL << 31)) >> 32;

            int row_stride = dct_frame->row_stride[plane_index];
            int pixel_y = block_y + v;
            int pixel_x = block_x + u;
            int pixel_offset = pixel_y * row_stride +
                               (pixel_x * dct_frame->byte_per_component);

            void *data = &dct_frame->data[plane_index][pixel_offset];
            *(int16_t *)data = coef;
          }
        }
      }
    }
  }

  return dct_frame;
}
