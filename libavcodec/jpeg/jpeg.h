#ifndef JPEG_H
#define JPEG_H

#include <emmintrin.h>
#include <immintrin.h>
#include <pmmintrin.h>
#include <stdint.h>
#include <xmmintrin.h>

#include "libavcodec/jpeg/jpeg_quant_table.h"
#include "libavutil/frame.h"

typedef struct {
    // Quantization tables.
    const uint8_t *quant_luminance;
    const uint8_t *quant_chrominance;

    // Floating-point quantization tables, used during DCT quantization.
    const float *quant_luminance_f;
    const float *quant_chrominance_f;
} JpegContext;

typedef enum {
    Baseline
} JpegEncodingMode;

typedef struct {
    // Destination path for the encoded JPEG file.
    const char *output_path;

    // Output pixel format and JPEG encoding mode.
    PixelFormat format;
    JpegEncodingMode encoding_mode;

    // Optional custom quantization tables. NULL uses encoder defaults.
    const uint8_t *quant_table_luma;
    const uint8_t *quant_table_chroma;

} JpegEncoderConfig;

static inline void jpeg_init_quantization_tables(
    JpegContext *jpeg_ctx, JpegEncoderConfig *config
) {
    if (config->quant_table_luma == NULL) {
        jpeg_ctx->quant_luminance = jpeg_luma_quant_default;
        jpeg_ctx->quant_luminance_f = jpeg_luma_quant_default_f;
    } else {
        jpeg_ctx->quant_luminance = config->quant_table_luma;
        for (int i = 0; i < 8; i++) {
            const uint8_t *quant_ptr = jpeg_ctx->quant_luminance + i * 8;
            const float *quant_ptr_f = jpeg_ctx->quant_luminance_f + i * 8;

            __m128i v8epi_quant = _mm_loadu_si64(quant_ptr);
            __m256i v32epi_quant = _mm256_cvtepi8_epi32(v8epi_quant);

            __m256 vps_qunat = _mm256_cvtepi32_ps(v32epi_quant);
            _mm256_store_ps((float *)quant_ptr_f, vps_qunat);
        }
    }

    if (config->quant_table_chroma == NULL) {
        jpeg_ctx->quant_chrominance = jpeg_chroma_quant_default;
        jpeg_ctx->quant_chrominance_f = jpeg_chroma_quant_default_f;
    } else {
        jpeg_ctx->quant_chrominance = config->quant_table_chroma;
        for (int i = 0; i < 8; i++) {
            const uint8_t *quant_ptr = jpeg_ctx->quant_chrominance + i * 8;
            const float *quant_ptr_f = jpeg_ctx->quant_chrominance_f + i * 8;

            __m128i v8epi_quant = _mm_loadu_si64(quant_ptr);
            __m256i v32epi_quant = _mm256_cvtepi8_epi32(v8epi_quant);

            __m256 vps_qunat = _mm256_cvtepi32_ps(v32epi_quant);
            _mm256_store_ps((float *)quant_ptr_f, vps_qunat);
        }
    }
}

// clang-format off
static const int jpeg_zigzag_order[64] = {
    0,  1,  5,  6,  14, 15, 27, 28,
    2,  4,  7,  13, 16, 26, 29, 42,
    3,  8,  12, 17, 25, 30, 41, 43,
    9,  11, 18, 24, 31, 40, 44, 53,
    10, 19, 23, 32, 39, 45, 52, 54,
    20, 22, 33, 38, 46, 51, 55, 60,
    21, 34, 37, 47, 50, 56, 59, 61,
    35, 36, 48, 49, 57, 58, 62, 63
};

#endif
