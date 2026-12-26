#include "libtransform/rgb2yuv.h"
#include "libavutil/common.h"
#include "libavutil/frame.h"
#include <math.h>
#include <stdint.h>
#define YUV_PLANE_COUNT 3

void rgb2yuv(AVFrame *frame, PixelFormat yuv_format, int color_standard, char range) {
    switch (frame->format) {
        case AV_PIX_FMT_RGB:
        case AV_PIX_FMT_RGBA:
            break;
        case AV_PIX_FMT_YUV444P:
        case AV_PIX_FMT_YUV422P:
        case AV_PIX_FMT_YUV420P:
            return;

            // NOTE not supported
        default:
            return;
    }
    frame->format = yuv_format;

    bool legal_range = range == LegalRange;

    coeff_row coeff = get_coefficients(color_standard);
    unsigned Kr = (*coeff)[0];
    unsigned Kg = (*coeff)[1];
    unsigned Kb = (*coeff)[2];
    unsigned Ku = (*coeff)[3];
    unsigned Kv = (*coeff)[4];

    /*
     * Process pixels in 2x2 blocks and average their chroma samples
     * when downsampling is required.
     *
     *   [x1][x2]       -> [avg]
     *   [y1][y2]
     *
     *   avg = (x1 + x2 + y1 + y2) / 4
     *
     * The exact sampling pattern depends on the selected chroma
     * subsampling mode (e.g. 4:2:0, 4:2:2).
     */

    for (int y = frame->crop_top; y < frame->processing_res.height; y += 2) {
        for (int x = frame->crop_left; x < frame->processing_res.width; x += 2) {
            uint8_t y_block[2][2] = {{0}};
            uint8_t u_block[2][2] = {{0}};
            uint8_t v_block[2][2] = {{0}};
            uint8_t (*(blocks[3]))[2][2] = {&y_block, &u_block, &v_block};

            for (int block_y = 0; block_y < 2; block_y++) {
                unsigned row_offset = (y + block_y) * frame->row_stride[0];
                bool pass_y_limit = (y + block_y) >= frame->processing_res.height;

                for (int block_x = 0; block_x < 2; block_x++) {
                    bool pass_x_limit = (x + block_x) >= frame->processing_res.width;

                    if (pass_x_limit) {
                        // Forward Fill the value
                        y_block[block_y][block_x] = y_block[block_y][block_x - 1];
                        u_block[block_y][block_x] = u_block[block_y][block_x - 1];
                        v_block[block_y][block_x] = v_block[block_y][block_x - 1];
                        break;
                    }
                    if (pass_y_limit) {
                        // Forward Fill the value
                        y_block[block_y][block_x] = y_block[block_y - 1][block_x];
                        u_block[block_y][block_x] = u_block[block_y - 1][block_x];
                        v_block[block_y][block_x] = v_block[block_y - 1][block_x];
                        continue;
                    }

                    int R = frame->data[0][row_offset + x + block_x];
                    int G = frame->data[1][row_offset + x + block_x];
                    int B = frame->data[2][row_offset + x + block_x];

                    uint64_t y_q16 = (Kr * R) + (Kg * G) + (Kb * B);
                    int Y = (y_q16 + (1ULL << 15))
                            >> 16; // round(y_q16 / (float)scaling_factor)

                    uint64_t u_q32 = (((uint64_t)Ku * B) << 16) - (Ku * y_q16)
                                     + (chroma_level_shift_q16 << 16);
                    int U = (u_q32 + (1ULL << 31)) >> 32;

                    uint64_t v_q32 = (((uint64_t)Kv * R) << 16) - (Kv * y_q16)
                                     + (chroma_level_shift_q16 << 16);
                    int V = (v_q32 + (1ULL << 31)) >> 32;

                    if (legal_range) {
                        Y = ((219 * Y + 127) / 255) + 16; // round((219 * Y / 255.0)) + 16
                        U = ((224 * U + 127) / 255) + 16;
                        V = ((224 * V + 127) / 255) + 16;
                    }

                    y_block[block_y][block_x] = Y;
                    u_block[block_y][block_x] = U;
                    v_block[block_y][block_x] = V;
                }
            }

            for (int i = 0; i < YUV_PLANE_COUNT; i++) {
                uint8_t (*block)[2][2] = blocks[i];

                bool is_y_plane = i == 0;
                bool is_sampled =
                    yuv_format == AV_PIX_FMT_YUV420P || yuv_format == AV_PIX_FMT_YUV422P;

                if (!is_sampled || is_y_plane) {
                    for (int block_y = 0; block_y < 2; block_y++) {
                        bool pass_y_limit = (y + block_y) >= frame->processing_res.height;
                        if (pass_y_limit) {
                            break;
                        }

                        for (int block_x = 0; block_x < 2; block_x++) {
                            bool pass_x_limit =
                                (x + block_x) >= frame->processing_res.width;
                            if (pass_x_limit) {
                                break;
                            }

                            unsigned row_offset = frame->row_stride[i] * (y + block_y);
                            frame->data[i][row_offset + x + block_x] =
                                (*block)[block_y][block_x];
                        }
                    }
                } else if (yuv_format == AV_PIX_FMT_YUV422P) {
                    for (int block_y = 0; block_y < 2; block_y++) {
                        bool pass_y_limit = (y + block_y) >= frame->processing_res.height;
                        if (pass_y_limit) {
                            break;
                        }

                        unsigned sum = (*block)[block_y][0] + (*block)[block_y][1];
                        uint8_t average = (sum + 1) / 2; // round(sum / 2.0)

                        unsigned row_offset = frame->row_stride[i] * (y + block_y);
                        unsigned offset = row_offset + (x / 2);

                        frame->data[i][offset] = average;
                    }
                } else if (yuv_format == AV_PIX_FMT_YUV420P) {
                    unsigned sum =
                        (*block)[0][0] + (*block)[0][1] + (*block)[1][0] + (*block)[1][1];
                    uint8_t average = round(sum / 4.0);

                    unsigned row_offset = frame->row_stride[i] * (y / 2);
                    unsigned offset = row_offset + (x / 2);

                    frame->data[i][offset] = average;
                }
            }
        }
    }
}
