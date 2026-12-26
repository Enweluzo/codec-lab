#include "libavutil/dct/_test_sample.h"
#include "libavutil/dct/dct.h"
#include "libavutil/frame.h"
#include "libavutil/terminal.h"
#include <stdint.h>
#include <stdio.h>

extern void dct8_test();

void dct_test() {
    dct8_test();
}

void dct8_test() {
    const unsigned width = 16;
    const unsigned height = 16;
    AVFrame frame = {
        .processing_res = {.height = height, .width = width},
        .display_res = {.width = width, .height = height},
        .plane_count = 3,
        .row_stride = {[0 ... 2] = width},
        .format = AV_PIX_FMT_YUV444P,
        .color_standard = BT601
    };
    frame.data[0] = &dct_test_frames[0][0];
    frame.data[1] = &dct_test_frames[1][0];
    frame.data[2] = &dct_test_frames[2][0];

    AVFrame *dct_frame = dct_8(&frame);

    bool test_passed = true;

    for (int plane = 0; plane < 3; ++plane) {
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < height; y++) {
                int gen_row_offset = width * y;
                int row_offset = dct_frame->row_stride[plane] * y;
                int gen_offset = gen_row_offset + x;
                int offset = row_offset + (x * 2);
                int16_t *data = (void *)&dct_frame->data[plane][offset];

                int dif = dct_expected[plane][gen_offset] - *data;
                test_passed = (dif == 0) || (dif == -1) || (dif == 1);
                if (!test_passed) {
                    goto exit_check;
                }
            }
        }
    }
exit_check:

    if (test_passed) {
        printf(CSI_COLOR_GREEN "SUCCESS" CSI_COLOR_RESET ": DCT 8 Parsing\n");
    } else {
        printf(CSI_COLOR_RED "FAILED" CSI_COLOR_RESET ": DCT 8 Parsing\n");
    }
}
