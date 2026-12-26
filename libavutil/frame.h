#ifndef AV_FRAME_H
#define AV_FRAME_H

#include "libavutil/common.h"
#include <stddef.h>
#include <stdint.h>

// clang-format off
typedef enum {
  AV_PIX_FMT_RGB,
  AV_PIX_FMT_RGBA,

  AV_PIX_FMT_YUV444P,   ///< planar YUV 4:4:4, 24bpp, (1 Cr & Cb sample per 1x1 Y samples)
  AV_PIX_FMT_YUV422P,   ///< planar YUV 4:2:2, 16bpp, (1 Cr & Cb sample per 2x1 Y samples)
  AV_PIX_FMT_YUV420P,   ///< planar YUV 4:2:0, 12bpp, (1 Cr & Cb sample per 2x2 Y samples)
  AV_PIX_FMT_YUV444P16,
  AV_PIX_FMT_YUV422P16,
  AV_PIX_FMT_YUV420P16,

} PixelFormat;

// clang-format on

typedef struct {
#define AV_NUM_DATA_POINTERS 4
    uint8_t plane_count;

    uint8_t *data[AV_NUM_DATA_POINTERS]; // Pointer to frame plane

    int row_stride[AV_NUM_DATA_POINTERS]; // Size of byte for each row

    PixelFormat format;

    Resolution display_res;
    Resolution processing_res;

    /**
     * The number of pixels to discard from the
     * top/bottom/left/right border of the frame to obtain the sub-rectangle of
     * the frame intended for presentation.
     */
    size_t crop_top;
    size_t crop_bottom;
    size_t crop_left;
    size_t crop_right;

#define BT601  0
#define BT709  1
#define BT2020 2
    int color_standard; // Defines the color standard for YUV conversion, e.g.
                        // BT.601, BT.709, or BT.2020.
} AVFrame;

extern AVFrame *av_frame_alloc(unsigned width, unsigned height, const PixelFormat format);
extern void av_frame_free(AVFrame *av_frame);

extern int get_pixel_bit_depth(PixelFormat format);
extern int get_byte_per_component(PixelFormat format);

#endif
