#ifndef JPEG_BASELINE_H
#define JPEG_BASELINE_H

#include "libavcodec/jpeg/jpeg.h"
#include "libavutil/frame.h"
extern void jpeg_baseline_quantize(AVFrame *frame, JpegContext *jpeg_ctx);
extern void jpeg_baseline_zigzag(AVFrame *frame);

#endif
