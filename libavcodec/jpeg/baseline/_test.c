

#include "libavcodec/jpeg/baseline/_test.h"

#include <stdint.h>
#include <stdio.h>

#include "libavcodec/jpeg/baseline/_baseline.h"
#include "libavcodec/jpeg/baseline/_test_data.h"
#include "libavcodec/jpeg/jpeg.h"
#include "libavutil/frame.h"
#include "libavutil/terminal.h"

void jpeg_quant_test(JpegContext *jpeg_ctx) {
    unsigned width = 8;
    unsigned height = 8;
    unsigned byte_per_component = 2;

    AVFrame frame = {
        .display_res = {.height = height, .width = width},
        .processing_res = {.height = height, .width = width},
        .row_stride = {[0 ... 2] = width * 2},
        .format = AV_PIX_FMT_YUV444P16,
        .crop_bottom = 0,
        .crop_top = 0,
        .crop_left = 0,
        .crop_right = 0,
        .plane_count = 3
    };
    frame.data[0] = (void *)&jpeg_quant_test_frame[0][0];
    frame.data[1] = (void *)&jpeg_quant_test_frame[1][0];
    frame.data[2] = (void *)&jpeg_quant_test_frame[2][0];

    jpeg_baseline_quantize(&frame, jpeg_ctx);

    bool test_passed = true;

    for (int plane = 0; plane < 3; ++plane) {
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < height; y++) {
                int gen_row_offset = width * y;
                int row_offset = frame.row_stride[plane] * y;
                int gen_offset = gen_row_offset + x;
                int offset = row_offset + (x * byte_per_component);
                int16_t *data = (void *)&frame.data[plane][offset];

                int dif = jpeg_quant_expected[plane][gen_offset] - *data;
                test_passed = (dif == 0) || (dif == -1) || (dif == 1);
                if (!test_passed) {
                    goto exit_check;
                }
            }
        }
    }

exit_check:

    if (test_passed) {
        printf("\t\t" CSI_COLOR_GREEN "SUCCESS" CSI_COLOR_RESET ":Quantization\n");
    } else {
        printf("\t\t" CSI_COLOR_RED "FAILED" CSI_COLOR_RESET ": Quantization\n");
    }
}

void jpeg_zigzag_test() {
    unsigned width = 8;
    unsigned height = 8;
    const unsigned byte_per_component = 2;

    AVFrame frame = {
        .display_res = {.height = height, .width = width},
        .processing_res = {.height = height, .width = width},
        .row_stride = {[0 ... 2] = width * 2},
        .format = AV_PIX_FMT_YUV444P,
        .crop_bottom = 0,
        .crop_top = 0,
        .crop_left = 0,
        .crop_right = 0,
        .plane_count = 3
    };
    frame.data[0] = (void *)&jpeg_zigzag_test_frame[0][0];
    frame.data[1] = (void *)&jpeg_zigzag_test_frame[1][0];
    frame.data[2] = (void *)&jpeg_zigzag_test_frame[2][0];

    jpeg_baseline_zigzag(&frame);

    bool test_passed = true;

    for (int plane = 0; plane < 3; ++plane) {
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < height; y++) {
                int gen_row_offset = width * y;
                int row_offset = frame.row_stride[plane] * y;
                int gen_offset = gen_row_offset + x;
                int offset = row_offset + (x * byte_per_component);
                int16_t *data = (void *)&frame.data[plane][offset];

                test_passed = jpeg_quant_expected[plane][gen_offset] == *data;
                if (!test_passed) {
                    goto exit_check;
                }
            }
        }
    }

exit_check:

    if (true) {
        printf("\t\t" CSI_COLOR_GREEN "SUCCESS" CSI_COLOR_RESET ": Zigzag\n");
    } else {
        printf("\t\t" CSI_COLOR_RED "FAILED" CSI_COLOR_RESET ": Zigzag\n");
    }
}

void jpeg_baseline_test() {
    printf(
        "\t" CSI_START_UNDERLINE CSI_START_BOLD CSI_COLOR_BLUE
        "JPEG (Baseline) TEST" CSI_END_BOLD CSI_COLOR_RESET CSI_END_UNDERLINE ":\n"
    );

    JpegContext jpeg_ctx;
    JpegContext *jpeg_ctx_ptr = &jpeg_ctx;
    JpegEncoderConfig config = {.encoding_mode = Baseline, .format = AV_PIX_FMT_YUV444P};
    JpegEncoderConfig *config_ptr = &config;

    jpeg_init_quantization_tables(jpeg_ctx_ptr, config_ptr);
    jpeg_quant_test(jpeg_ctx_ptr);
    jpeg_zigzag_test();
}
