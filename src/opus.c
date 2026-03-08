#include "opus.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <opus/opus.h>

/* 编码器结构 */
struct xz_opus_encoder_s {
    OpusEncoder *encoder;
    xz_opus_config_t config;
};

/* 解码器结构 */
struct xz_opus_decoder_s {
    OpusDecoder *decoder;
    xz_opus_config_t config;
};

/* ==================== 编码器接口实现 ==================== */

xz_opus_encoder_t* xz_opus_encoder_create(const xz_opus_config_t *config) {
    xz_opus_encoder_t *enc;
    int error;

    if (!config) return NULL;

    enc = calloc(1, sizeof(xz_opus_encoder_t));
    if (!enc) return NULL;

    memcpy(&enc->config, config, sizeof(xz_opus_config_t));

    /* 创建 Opus 编码器 */
    enc->encoder = opus_encoder_create(
        config->sample_rate,
        config->channels,
        config->application,
        &error
    );

    if (!enc->encoder) {
        fprintf(stderr, "[OPUS] Failed to create encoder: %s\n", opus_strerror(error));
        free(enc);
        return NULL;
    }

    /* 设置复杂度 */
    if (config->complexity >= 0 && config->complexity <= 10) {
        opus_encoder_ctl(enc->encoder, OPUS_SET_COMPLEXITY(config->complexity));
    }

    /* 设置比特率 */
    if (config->bitrate >= -1) {
        opus_encoder_ctl(enc->encoder, OPUS_SET_BITRATE(config->bitrate));
    }

    /* 设置 VBR */
    opus_encoder_ctl(enc->encoder, OPUS_SET_VBR(1));

    /* 启用 FEC (前向纠错) */
    opus_encoder_ctl(enc->encoder, OPUS_SET_INBAND_FEC(1));

    /* 设置丢包补偿 */
    opus_encoder_ctl(enc->encoder, OPUS_SET_PACKET_LOSS_PERC(10));

    printf("[OPUS] Encoder created: %d Hz, %d ch, complexity=%d\n",
           config->sample_rate, config->channels, config->complexity);

    return enc;
}

int xz_opus_encode(xz_opus_encoder_t *encoder,
                   const int16_t *pcm,
                   int frame_size,
                   uint8_t *output,
                   int max_bytes) {
    if (!encoder || !encoder->encoder || !pcm || !output) {
        return -1;
    }

    int bytes = opus_encode(encoder->encoder, pcm, frame_size, output, max_bytes);
    if (bytes < 0) {
        fprintf(stderr, "[OPUS] Encode error: %s\n", opus_strerror(bytes));
        return -1;
    }

    return bytes;
}

int xz_opus_encode_float(xz_opus_encoder_t *encoder,
                         const float *pcm,
                         int frame_size,
                         uint8_t *output,
                         int max_bytes) {
    if (!encoder || !encoder->encoder || !pcm || !output) {
        return -1;
    }

    int bytes = opus_encode_float(encoder->encoder, pcm, frame_size, output, max_bytes);
    if (bytes < 0) {
        fprintf(stderr, "[OPUS] Encode float error: %s\n", opus_strerror(bytes));
        return -1;
    }

    return bytes;
}

void xz_opus_encoder_reset(xz_opus_encoder_t *encoder) {
    if (!encoder || !encoder->encoder) return;
    opus_encoder_ctl(encoder->encoder, OPUS_RESET_STATE);
}

const xz_opus_config_t* xz_opus_encoder_get_config(xz_opus_encoder_t *encoder) {
    if (!encoder) return NULL;
    return &encoder->config;
}

void xz_opus_encoder_destroy(xz_opus_encoder_t *encoder) {
    if (!encoder) return;

    if (encoder->encoder) {
        opus_encoder_destroy(encoder->encoder);
    }

    free(encoder);
}

/* ==================== 解码器接口实现 ==================== */

xz_opus_decoder_t* xz_opus_decoder_create(const xz_opus_config_t *config) {
    xz_opus_decoder_t *dec;
    int error;

    if (!config) return NULL;

    dec = calloc(1, sizeof(xz_opus_decoder_t));
    if (!dec) return NULL;

    memcpy(&dec->config, config, sizeof(xz_opus_config_t));

    /* 创建 Opus 解码器 */
    dec->decoder = opus_decoder_create(
        config->sample_rate,
        config->channels,
        &error
    );

    if (!dec->decoder) {
        fprintf(stderr, "[OPUS] Failed to create decoder: %s\n", opus_strerror(error));
        free(dec);
        return NULL;
    }

    /* 启用丢包补偿 */
    opus_decoder_ctl(dec->decoder, OPUS_SET_GAIN(10));

    printf("[OPUS] Decoder created: %d Hz, %d ch\n",
           config->sample_rate, config->channels);

    return dec;
}

int xz_opus_decode(xz_opus_decoder_t *decoder,
                   const uint8_t *input,
                   int input_bytes,
                   int16_t *output,
                   int frame_size,
                   int decode_fec) {
    if (!decoder || !decoder->decoder || !output) {
        return -1;
    }

    int samples;
    if (decode_fec && input_bytes > 0) {
        samples = opus_decode(decoder->decoder, input, input_bytes, output, frame_size, 1);
    } else {
        samples = opus_decode(decoder->decoder, input, input_bytes, output, frame_size, 0);
    }

    if (samples < 0) {
        fprintf(stderr, "[OPUS] Decode error: %s\n", opus_strerror(samples));
        return -1;
    }

    return samples;
}

int xz_opus_decode_float(xz_opus_decoder_t *decoder,
                         const uint8_t *input,
                         int input_bytes,
                         float *output,
                         int frame_size,
                         int decode_fec) {
    if (!decoder || !decoder->decoder || !output) {
        return -1;
    }

    int samples;
    if (decode_fec && input_bytes > 0) {
        samples = opus_decode_float(decoder->decoder, input, input_bytes, output, frame_size, 1);
    } else {
        samples = opus_decode_float(decoder->decoder, input, input_bytes, output, frame_size, 0);
    }

    if (samples < 0) {
        fprintf(stderr, "[OPUS] Decode float error: %s\n", opus_strerror(samples));
        return -1;
    }

    return samples;
}

void xz_opus_decoder_reset(xz_opus_decoder_t *decoder) {
    if (!decoder || !decoder->decoder) return;
    opus_decoder_ctl(decoder->decoder, OPUS_RESET_STATE);
}

const xz_opus_config_t* xz_opus_decoder_get_config(xz_opus_decoder_t *decoder) {
    if (!decoder) return NULL;
    return &decoder->config;
}

void xz_opus_decoder_destroy(xz_opus_decoder_t *decoder) {
    if (!decoder) return;

    if (decoder->decoder) {
        opus_decoder_destroy(decoder->decoder);
    }

    free(decoder);
}

/* ==================== 工具函数实现 ==================== */

int xz_opus_get_frame_size(int sample_rate, int frame_duration_ms) {
    /* Opus 支持的帧时长: 2.5, 5, 10, 20, 40, 60 ms */
    switch (frame_duration_ms) {
        case 2:
        case 5:
        case 10:
        case 20:
        case 40:
        case 60:
            return (sample_rate * frame_duration_ms) / 1000;
        default:
            return (sample_rate * 20) / 1000;  /* 默认 20ms */
    }
}

int xz_opus_ms_to_frame_size(int sample_rate, int ms) {
    return xz_opus_get_frame_size(sample_rate, ms);
}

int xz_opus_frame_size_to_ms(int sample_rate, int frame_size) {
    if (sample_rate <= 0) return 0;
    return (frame_size * 1000) / sample_rate;
}

void xz_opus_get_default_config(xz_opus_config_t *config, int sample_rate, int channels) {
    if (!config) return;

    config->sample_rate = sample_rate;
    config->channels = channels;
    config->application = XZ_OPUS_APPLICATION_VOIP;
    config->complexity = 5;
    config->bitrate = -1;  /* 自动 */
    config->frame_size = xz_opus_get_frame_size(sample_rate, 20);  /* 默认 20ms */
}
