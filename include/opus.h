#ifndef XIAOZHI_OPUS_H
#define XIAOZHI_OPUS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Opus 编码器句柄 */
typedef struct xz_opus_encoder_s xz_opus_encoder_t;

/* Opus 解码器句柄 */
typedef struct xz_opus_decoder_s xz_opus_decoder_t;

/* Opus 配置参数 */
typedef struct {
    int sample_rate;      /* 采样率 (8000, 12000, 16000, 24000, 48000) */
    int channels;         /* 声道数 (1 或 2) */
    int application;      /* 应用类型 (VOIP=2048, AUDIO=2049, LOW_DELAY=2051) */
    int complexity;       /* 复杂度 (0-10, 默认 10) */
    int bitrate;          /* 比特率 (bps, -1=自动, 0=VBR/最大) */
    int frame_size;       /* 帧大小 (样本数, 如 2.5ms=120, 5ms=240 等) */
} xz_opus_config_t;

/* ==================== 编码器接口 ==================== */

/* 创建 Opus 编码器 */
xz_opus_encoder_t* xz_opus_encoder_create(const xz_opus_config_t *config);

/* 编码音频帧
 * 返回值: 编码后的字节数，负值表示错误
 */
int xz_opus_encode(xz_opus_encoder_t *encoder,
                   const int16_t *pcm,
                   int frame_size,
                   uint8_t *output,
                   int max_bytes);

/* 编码音频帧 (float 输入) */
int xz_opus_encode_float(xz_opus_encoder_t *encoder,
                         const float *pcm,
                         int frame_size,
                         uint8_t *output,
                         int max_bytes);

/* 重置编码器状态 */
void xz_opus_encoder_reset(xz_opus_encoder_t *encoder);

/* 获取配置参数 */
const xz_opus_config_t* xz_opus_encoder_get_config(xz_opus_encoder_t *encoder);

/* 销毁编码器 */
void xz_opus_encoder_destroy(xz_opus_encoder_t *encoder);

/* ==================== 解码器接口 ==================== */

/* 创建 Opus 解码器 */
xz_opus_decoder_t* xz_opus_decoder_create(const xz_opus_config_t *config);

/* 解码音频帧
 * 返回值: 解码后的样本数，负值表示错误
 */
int xz_opus_decode(xz_opus_decoder_t *decoder,
                   const uint8_t *input,
                   int input_bytes,
                   int16_t *output,
                   int frame_size,
                   int decode_fec);

/* 解码音频帧 (float 输出) */
int xz_opus_decode_float(xz_opus_decoder_t *decoder,
                         const uint8_t *input,
                         int input_bytes,
                         float *output,
                         int frame_size,
                         int decode_fec);

/* 重置解码器状态 */
void xz_opus_decoder_reset(xz_opus_decoder_t *decoder);

/* 获取配置参数 */
const xz_opus_config_t* xz_opus_decoder_get_config(xz_opus_decoder_t *decoder);

/* 销毁解码器 */
void xz_opus_decoder_destroy(xz_opus_decoder_t *decoder);

/* ==================== 工具函数 ==================== */

/* 获取帧大小 (样本数) */
int xz_opus_get_frame_size(int sample_rate, int frame_duration_ms);

/* 将毫秒转换为帧大小 */
int xz_opus_ms_to_frame_size(int sample_rate, int ms);

/* 将帧大小转换为毫秒 */
int xz_opus_frame_size_to_ms(int sample_rate, int frame_size);

/* 获取默认配置 */
void xz_opus_get_default_config(xz_opus_config_t *config, int sample_rate, int channels);

/* ==================== 常量定义 ==================== */

#define XZ_OPUS_MAX_FRAME_SIZE      5760    /* 最大帧大小 (48kHz * 120ms) */
#define XZ_OPUS_MAX_PACKET_SIZE     1500    /* 最大包大小 (字节) */
#define XZ_OPUS_MAX_ENCODED_BYTES   4000    /* 最大编码字节 */

/* 应用类型 */
#define XZ_OPUS_APPLICATION_VOIP         2048
#define XZ_OPUS_APPLICATION_AUDIO        2049
#define XZ_OPUS_APPLICATION_LOW_DELAY    2051

/* 带宽 */
#define XZ_OPUS_BANDWIDTH_NARROWBAND     1101
#define XZ_OPUS_BANDWIDTH_MEDIUMBAND     1102
#define XZ_OPUS_BANDWIDTH_WIDEBAND       1103
#define XZ_OPUS_BANDWIDTH_SUPERWIDEBAND  1104
#define XZ_OPUS_BANDWIDTH_FULLBAND       1105

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_OPUS_H */
