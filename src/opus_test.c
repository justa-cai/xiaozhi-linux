/* Opus 编解码测试程序 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include "opus.h"

/* 生成测试音频（正弦波） */
static void generate_sine_wave(int16_t *buffer, int samples, int freq, int sample_rate) {
    for (int i = 0; i < samples; i++) {
        double t = (double)i / sample_rate;
        buffer[i] = (int16_t)(sin(2 * 3.14159 * freq * t) * 16000);
    }
}

/* 计算信噪比 */
static double calculate_snr(const int16_t *original, const int16_t *decoded, int samples) {
    double signal_power = 0;
    double noise_power = 0;

    for (int i = 0; i < samples; i++) {
        signal_power += (double)original[i] * original[i];
        double diff = original[i] - decoded[i];
        noise_power += diff * diff;
    }

    if (noise_power < 1e-10) return 100.0;
    return 10 * log10(signal_power / noise_power);
}

/* 测试编解码循环 */
static int test_encode_decode(int sample_rate, int channels, int frame_ms) {
    xz_opus_config_t config;
    xz_opus_encoder_t *encoder;
    xz_opus_decoder_t *decoder;
    int16_t *pcm_in;
    int16_t *pcm_out;
    uint8_t *opus_data;
    int frame_size;
    int encoded_bytes;

    printf("\n=== Opus Encode/Decode Test ===\n");
    printf("Sample Rate: %d Hz\n", sample_rate);
    printf("Channels: %d\n", channels);
    printf("Frame Duration: %d ms\n\n", frame_ms);

    /* 获取默认配置 */
    xz_opus_get_default_config(&config, sample_rate, channels);
    config.frame_size = xz_opus_get_frame_size(sample_rate, frame_ms);
    frame_size = config.frame_size;

    /* 创建编码器 */
    encoder = xz_opus_encoder_create(&config);
    if (!encoder) {
        fprintf(stderr, "Failed to create encoder\n");
        return -1;
    }

    /* 创建解码器 */
    decoder = xz_opus_decoder_create(&config);
    if (!decoder) {
        fprintf(stderr, "Failed to create decoder\n");
        xz_opus_encoder_destroy(encoder);
        return -1;
    }

    /* 分配缓冲区 */
    pcm_in = malloc(frame_size * channels * sizeof(int16_t));
    pcm_out = malloc(frame_size * channels * sizeof(int16_t));
    opus_data = malloc(XZ_OPUS_MAX_ENCODED_BYTES);

    /* 生成测试音频 (440Hz 正弦波) */
    generate_sine_wave(pcm_in, frame_size * channels, 440, sample_rate);

    /* 编码 */
    encoded_bytes = xz_opus_encode(encoder, pcm_in, frame_size, opus_data, XZ_OPUS_MAX_ENCODED_BYTES);
    if (encoded_bytes < 0) {
        fprintf(stderr, "Encode failed\n");
        free(pcm_in);
        free(pcm_out);
        free(opus_data);
        xz_opus_encoder_destroy(encoder);
        xz_opus_decoder_destroy(decoder);
        return -1;
    }

    printf("Encoded %d samples -> %d bytes\n", frame_size, encoded_bytes);
    printf("Bitrate: ~%.1f kbps\n", (encoded_bytes * 8.0 * sample_rate) / (frame_size * 1000));

    /* 解码 */
    int decoded_samples = xz_opus_decode(decoder, opus_data, encoded_bytes, pcm_out, frame_size, 0);
    if (decoded_samples < 0) {
        fprintf(stderr, "Decode failed\n");
        free(pcm_in);
        free(pcm_out);
        free(opus_data);
        xz_opus_encoder_destroy(encoder);
        xz_opus_decoder_destroy(decoder);
        return -1;
    }

    printf("Decoded %d samples\n", decoded_samples);

    /* 计算信噪比 */
    double snr = calculate_snr(pcm_in, pcm_out, frame_size * channels);
    printf("SNR: %.2f dB\n", snr);

    /* 清理 */
    free(pcm_in);
    free(pcm_out);
    free(opus_data);
    xz_opus_encoder_destroy(encoder);
    xz_opus_decoder_destroy(decoder);

    printf("\nTest complete!\n");
    return 0;
}

/* 测试多个帧 */
static int test_multiple_frames(int sample_rate, int channels, int frame_ms, int num_frames) {
    xz_opus_config_t config;
    xz_opus_encoder_t *encoder;
    xz_opus_decoder_t *decoder;
    int16_t *pcm_in;
    int16_t *pcm_out;
    uint8_t *opus_data;
    int frame_size;
    int total_encoded = 0;

    printf("\n=== Multiple Frames Test ===\n");
    printf("Sample Rate: %d Hz, Channels: %d, Frame: %d ms, Frames: %d\n\n",
           sample_rate, channels, frame_ms, num_frames);

    xz_opus_get_default_config(&config, sample_rate, channels);
    config.frame_size = xz_opus_get_frame_size(sample_rate, frame_ms);
    frame_size = config.frame_size;

    encoder = xz_opus_encoder_create(&config);
    decoder = xz_opus_decoder_create(&config);

    if (!encoder || !decoder) {
        fprintf(stderr, "Failed to create encoder/decoder\n");
        if (encoder) xz_opus_encoder_destroy(encoder);
        if (decoder) xz_opus_decoder_destroy(decoder);
        return -1;
    }

    pcm_in = malloc(frame_size * channels * sizeof(int16_t));
    pcm_out = malloc(frame_size * channels * sizeof(int16_t));
    opus_data = malloc(XZ_OPUS_MAX_ENCODED_BYTES);

    for (int i = 0; i < num_frames; i++) {
        /* 生成不同频率的测试音 */
        int freq = 440 + (i % 4) * 100;
        generate_sine_wave(pcm_in, frame_size * channels, freq, sample_rate);

        /* 编码 */
        int encoded_bytes = xz_opus_encode(encoder, pcm_in, frame_size, opus_data, XZ_OPUS_MAX_ENCODED_BYTES);
        if (encoded_bytes < 0) {
            fprintf(stderr, "Encode frame %d failed\n", i);
            break;
        }
        total_encoded += encoded_bytes;

        /* 解码 */
        int decoded_samples = xz_opus_decode(decoder, opus_data, encoded_bytes, pcm_out, frame_size, 0);
        if (decoded_samples < 0) {
            fprintf(stderr, "Decode frame %d failed\n", i);
            break;
        }

        printf("Frame %d: %d Hz -> %d bytes encoded, %d samples decoded\n",
               i, freq, encoded_bytes, decoded_samples);
    }

    printf("\nTotal encoded: %d bytes\n", total_encoded);
    printf("Average bitrate: ~%.1f kbps\n",
           (total_encoded * 8.0 * sample_rate) / (frame_size * num_frames * 1000));

    free(pcm_in);
    free(pcm_out);
    free(opus_data);
    xz_opus_encoder_destroy(encoder);
    xz_opus_decoder_destroy(decoder);

    printf("\nTest complete!\n");
    return 0;
}

int main(int argc, char *argv[]) {
    printf("=== Opus Codec Test Program ===\n");

    /* 解析参数 */
    int sample_rate = 16000;
    int channels = 1;
    int frame_ms = 20;
    int test_mode = 0;  /* 0=single, 1=multiple */

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-r") == 0 && i + 1 < argc) {
            sample_rate = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-c") == 0 && i + 1 < argc) {
            channels = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            frame_ms = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-multi") == 0) {
            test_mode = 1;
        } else if (strcmp(argv[i], "-help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: %s [OPTIONS]\n", argv[0]);
            printf("Options:\n");
            printf("  -r <rate>    Sample rate (8000-48000, default: 16000)\n");
            printf("  -c <ch>      Channels (1 or 2, default: 1)\n");
            printf("  -f <ms>      Frame duration in ms (2.5, 5, 10, 20, 40, 60, default: 20)\n");
            printf("  -multi       Test multiple frames\n");
            printf("  -help, -h    Show this help\n");
            return 0;
        }
    }

    if (test_mode == 0) {
        return test_encode_decode(sample_rate, channels, frame_ms);
    } else {
        return test_multiple_frames(sample_rate, channels, frame_ms, 10);
    }
}
