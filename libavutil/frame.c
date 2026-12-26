#include "libavutil/frame.h"
#include "libavutil/common.h"
#include "libavutil/log.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int get_pixel_bit_depth(PixelFormat format) {
    int bit_depth = 0;

    switch (format) {
        case AV_PIX_FMT_RGB:
        case AV_PIX_FMT_RGBA:
        case AV_PIX_FMT_YUV444P:
        case AV_PIX_FMT_YUV422P:
        case AV_PIX_FMT_YUV420P:
            bit_depth = 8;
            break;
        case AV_PIX_FMT_YUV444P16:
        case AV_PIX_FMT_YUV422P16:
        case AV_PIX_FMT_YUV420P16:
            bit_depth = 16;
            break;
    }
    return bit_depth;
}

int get_byte_per_component(PixelFormat format) {
    int byte_per_component = 0;

    switch (format) {
        case AV_PIX_FMT_RGB:
        case AV_PIX_FMT_RGBA:
        case AV_PIX_FMT_YUV444P:
        case AV_PIX_FMT_YUV422P:
        case AV_PIX_FMT_YUV420P:
            byte_per_component = 1;
            break;
        case AV_PIX_FMT_YUV444P16:
        case AV_PIX_FMT_YUV422P16:
        case AV_PIX_FMT_YUV420P16:
            byte_per_component = 2;
            break;
    }

    return byte_per_component;
}

AVFrame *av_frame_alloc(unsigned width, unsigned height, const PixelFormat format) {
    unsigned plane_count = 0;
    switch (format) {
        case AV_PIX_FMT_RGB:
        case AV_PIX_FMT_YUV444P:
        case AV_PIX_FMT_YUV420P:
        case AV_PIX_FMT_YUV422P:
        case AV_PIX_FMT_YUV444P16:
        case AV_PIX_FMT_YUV422P16:
        case AV_PIX_FMT_YUV420P16:
            plane_count = 3;
            break;

        case AV_PIX_FMT_RGBA:
            plane_count = 4;
            break;
    }

    unsigned byte_per_pixel = 0;
    switch (format) {
        case AV_PIX_FMT_YUV444P16:
        case AV_PIX_FMT_YUV422P16:
        case AV_PIX_FMT_YUV420P16:
            byte_per_pixel = 2;
            break;

        default:
            byte_per_pixel = 1;
            break;
    }

    unsigned width_padding = (64 - width % 64) % 64;
    unsigned height_padding = (64 - height % 64) % 64;
    unsigned padded_width = width + width_padding;
    unsigned padded_height = height + height_padding;

    AVFrame *frame = malloc(sizeof(AVFrame));
    frame->display_res.width = width;
    frame->display_res.height = height;
    frame->format = format;
    frame->crop_right = width_padding;
    frame->crop_bottom = height_padding;
    frame->crop_left = 0;
    frame->crop_top = 0;

    bool sampling = format == AV_PIX_FMT_YUV420P || format == AV_PIX_FMT_YUV422P;

    if (!sampling) {
        unsigned frame_size = padded_width * padded_height;
        uint8_t *buffer = malloc(plane_count * frame_size * byte_per_pixel);

        if (buffer == NULL) {
            log_oom();
            exit(EXIT_FAILURE);
        }

        for (int plane = 0; plane < plane_count; plane++) {
            frame->row_stride[plane] = padded_width * byte_per_pixel;
            frame->data[plane] = buffer + (plane * frame_size * byte_per_pixel);
        }
    } else {
        unsigned sampled_width = padded_width / 2;
        unsigned sampled_height = padded_height;

        if (format == AV_PIX_FMT_YUV420P) {
            sampled_height /= 2;
        }

        unsigned frame_size = padded_width * padded_height;
        unsigned sampled_frame_size = sampled_width * sampled_height;
        unsigned sampled_plane_count = plane_count - 1;
        unsigned sampled_buffer_size = sampled_frame_size * sampled_plane_count;
        unsigned buffer_size = (frame_size + sampled_buffer_size) * byte_per_pixel;

        uint8_t *buffer = malloc(buffer_size);
        if (buffer == NULL) {
            log_oom();
            exit(EXIT_FAILURE);
        }

        frame->row_stride[0] = padded_width * byte_per_pixel;
        frame->data[0] = buffer;

        uint8_t *sampled_buffer = buffer + frame_size;
        for (int sampled_plane = 0; sampled_plane < sampled_plane_count;
             sampled_plane++) {
            unsigned sampled_plane_index = sampled_plane + 1;

            frame->row_stride[sampled_plane_index] = sampled_width * byte_per_pixel;
            frame->data[sampled_plane_index] =
                sampled_buffer + (sampled_plane * sampled_frame_size);
        }
    }

    return frame;
}

void av_frame_free(AVFrame *av_frame) {
    free(av_frame->data[0]);
    free(av_frame);
}
