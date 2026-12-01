#ifndef DCT_H
#define DCT_H

#include "libavutil/frame.h"
#include <stdint.h>
extern void level_shift_64(uint8_t *src, int8_t *dest, int8_t shift);
AVFrame *dct_8(AVFrame *frame);

#endif
