#ifndef RGB2YUV_H
#define RGB2YUV_H

#include "libavutil/frame.h"

typedef const int (*coeff_row)[5];

/* Color space conversion coefficients for RGB -> YCbCr mapping.
 * Floating-point coefficients are scaled by 65536 to allow fixed-point
 * arithmetic.
 *
 * Entries are {
 *     Kr = Kr_f * 65536,
 *     Kg = Kg_f * 65536,
 *     Kb = Kb_f * 65536,
 *     Ku = scale_u * 65536,
 *     Kv = scale_v * 65536
 * }
 *
 * Kr_f + Kg_f + Kb_f = 1
 *
 * scale_u = 0.5 / (1 - Kb_f) // blue chrominance scaling
 * scale_v = 0.5 / (1 - Kr_f) // red chrominance scaling
 *
 * where:
 *     Yscaled = (Kr * R) + (Kg * G) + (Kb * B)
 *     Uscaled = Ku * (B - (Yscaled / 65536)) + (127.5 * 65536)
 *     Vscaled = Kv * (R - (Yscaled / 65536)) + (127.5 * 65536)
 *
 * The rgb_frame->resulting YCbCr values are in the full 8-bit range.
 */
static const uint64_t chroma_level_shift_q16 = 8355840;

static const int rgb2yuv_coeffs[3][5] = {
    {19595, 38470, 7471, 36984, 46745}, // BT.601
    {13933, 46871, 4732, 35318, 41615}, // BT.709
    {17216, 44433, 3886, 34834, 44443}, // BT.2020
};

static inline coeff_row get_coefficients(int color_standard) {
  return &rgb2yuv_coeffs[color_standard];
}

#define FullRange 'F'  // luma && chroma = 0 - 255
#define LegalRange 'L' // luma = 16 - 235 && chroma = 16 - 240

extern void rgb2yuv(AVFrame *rgb_frame, PixelFormat format, int color_standard,
                    char range);

#endif
