/*
 * Entry point to all the test
 * Note : not an actual test for main
 */
#include "libavcodec/bitmap/_test.h"
#include "libavcodec/jpeg/baseline/_test.h"
#include "libavutil/dct/_test.h"
#include "libavutil/test/hash.h"
#include "libavutil/test/huffman.h"
#include "libavutil/test/map.h"
#include "libavutil/test/run_length.h"
#include "libtransform/test/rgb2yuv.h"

void main_test() {
    bitmap_test();
    rgb2yuv_test();
    dct_test();
    run_length_test();
    hash_test();
    map_test();
    get_huffman_code_test();
    jpeg_baseline_test();
}
