#ifndef XIAOZHI_WEBRTC_AUDIO_H
#define XIAOZHI_WEBRTC_AUDIO_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* VAD 事件回调类型 */
typedef enum {
    WEBRTC_VAD_SILENCE = 0,      /* 静音/无语音 */
    WEBRTC_VAD_SPEECH = 1,       /* 检测到语音 */
    WEBRTC_VAD_ERROR = -1        /* 错误 */
} webrtc_vad_event_t;

/* VAD 事件回调函数 */
typedef void (*webrtc_vad_callback_t)(webrtc_vad_event_t event, void *user_data);

/* WebRTC 音频处理配置 */
typedef struct {
    int sample_rate;             /* 采样率 (8000, 16000, 32000, 48000) */
    int channels;                /* 声道数 (1 或 2) */
    int frame_size_ms;           /* 帧时长 (10, 20 ms) */

    /* AEC (回声消除) 配置 */
    bool aec_enabled;            /* 启用 AEC */
    int aec_suppression_level;   /* 抑制等级 (0=低, 1=中, 2=高) */

    /* AECM (移动端 AEC) 配置 */
    bool aecm_enabled;           /* 启用 AECM (与 AEC 二选一) */

    /* NS (噪声抑制) 配置 */
    bool ns_enabled;             /* 启用噪声抑制 */
    int ns_level;                /* 抑制等级 (0=低, 1=中, 2=高, 3=非常高) */

    /* AGC (自动增益控制) 配置 */
    bool agc_enabled;            /* 启用 AGC */
    int agc_mode;                /* AGC 模式 (1=固定, 2=自适应) */
    int agc_target_level;        /* 目标电平 (0-31) */

    /* VAD (语音活动检测) 配置 */
    bool vad_enabled;            /* 启用 VAD */
    int vad_frame_size_ms;       /* VAD 帧时长 (10, 20, 30 ms) */
    int vad_likelihood;          /* 检测阈值 (0=低, 1=中, 2=高, 3=非常高) */
    webrtc_vad_callback_t vad_callback;  /* VAD 事件回调 */
    void *vad_user_data;         /* VAD 回调用户数据 */

} webrtc_audio_config_t;

/* WebRTC 音频处理句柄 */
typedef struct webrtc_audio_processor_s webrtc_audio_processor_t;

/* ==================== 初始化/清理 ==================== */

/* 创建音频处理器 */
webrtc_audio_processor_t* webrtc_audio_processor_create(const webrtc_audio_config_t *config);

/* 销毁音频处理器 */
void webrtc_audio_processor_destroy(webrtc_audio_processor_t *processor);

/* ==================== 音频处理 ==================== */

/* 处理麦克风音频 (远端参考信号可选，用于 AEC)
 * 返回值: 处理后的帧大小，负值表示错误
 */
int webrtc_audio_process_mic(webrtc_audio_processor_t *processor,
                              const int16_t *mic_data,
                              int mic_samples,
                              const int16_t *far_data,
                              int far_samples,
                              int16_t *output);

/* 处理麦克风音频 (float 版本) */
int webrtc_audio_process_mic_float(webrtc_audio_processor_t *processor,
                                    const float *mic_data,
                                    int mic_samples,
                                    const float *far_data,
                                    int far_samples,
                                    float *output);

/* 处理远端音频 (用于 AEC 参考信号)
 * 在处理 mic 音频之前调用此函数，缓存远端信号
 */
int webrtc_audio_process_far(webrtc_audio_processor_t *processor,
                              const int16_t *far_data,
                              int far_samples);

/* 处理远端音频 (float 版本) */
int webrtc_audio_process_far_float(webrtc_audio_processor_t *processor,
                                    const float *far_data,
                                    int far_samples);

/* ==================== AEC 控制 ==================== */

/* 设置 AEC 延迟估计 (样本数) */
int webrtc_audio_set_aec_delay(webrtc_audio_processor_t *processor, int delay_samples);

/* 获取 AEC 延迟估计 */
int webrtc_audio_get_aec_delay(webrtc_audio_processor_t *processor);

/* 启用/禁用 AEC */
int webrtc_audio_enable_aec(webrtc_audio_processor_t *processor, bool enable);

/* ==================== VAD 控制 ==================== */

/* 获取当前 VAD 状态 */
webrtc_vad_event_t webrtc_audio_get_vad_state(webrtc_audio_processor_t *processor);

/* 启用/禁用 VAD */
int webrtc_audio_enable_vad(webrtc_audio_processor_t *processor, bool enable);

/* 设置 VAD 回调 */
int webrtc_audio_set_vad_callback(webrtc_audio_processor_t *processor,
                                   webrtc_vad_callback_t callback,
                                   void *user_data);

/* 手动检测 VAD (处理一帧并返回 VAD 状态) */
webrtc_vad_event_t webrtc_audio_detect_vad(webrtc_audio_processor_t *processor,
                                            const int16_t *audio_data,
                                            int samples);

/* ==================== 状态查询 ==================== */

/* 获取配置 */
const webrtc_audio_config_t* webrtc_audio_get_config(webrtc_audio_processor_t *processor);

/* 获取帧大小 (样本数) */
int webrtc_audio_get_frame_size(webrtc_audio_processor_t *processor);

/* 重置处理器状态 */
void webrtc_audio_processor_reset(webrtc_audio_processor_t *processor);

/* ==================== 工具函数 ==================== */

/* 获取默认配置 */
void webrtc_audio_get_default_config(webrtc_audio_config_t *config, int sample_rate, int channels);

/* 获取支持的最小帧大小 */
int webrtc_audio_get_min_frame_size(void);

/* 获取支持的帧大小列表 */
const int* webrtc_audio_get_supported_frame_sizes(int *count);

/* 检查配置是否有效 */
bool webrtc_audio_is_config_valid(const webrtc_audio_config_t *config);

/* ==================== 常量定义 ==================== */

#define WEBRTC_MIN_SAMPLE_RATE     8000
#define WEBRTC_MAX_SAMPLE_RATE     48000
#define WEBRTC_MIN_CHANNELS        1
#define WEBRTC_MAX_CHANNELS        2
#define WEBRTC_MIN_FRAME_MS        10
#define WEBRTC_MAX_FRAME_MS        30

/* NS 等级 */
#define WEBRTC_NS_LEVEL_LOW        0
#define WEBRTC_NS_LEVEL_MODERATE   1
#define WEBRTC_NS_LEVEL_HIGH       2
#define WEBRTC_NS_LEVEL_VERY_HIGH  3

/* AGC 模式 */
#define WEBRTC_AGC_MODE_FIXED      1
#define WEBRTC_AGC_MODE_ADAPTIVE   2
#define WEBRTC_AGC_MODE_DIGITAL    3

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_WEBRTC_AUDIO_H */
