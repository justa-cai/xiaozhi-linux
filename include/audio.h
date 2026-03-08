#ifndef XIAOZHI_AUDIO_H
#define XIAOZHI_AUDIO_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 音频配置参数 */
typedef struct {
    uint32_t sample_rate;      /* 采样率 (16000, 24000, 44100, 48000) */
    uint8_t channels;          /* 声道数 (1=单声道, 2=立体声) */
    uint8_t bits_per_sample;   /* 每样本位数 (16) */
    uint32_t frame_duration;   /* 帧时长(毫秒) */
} audio_config_t;

/* 录音设备句柄 */
typedef struct audio_record_s audio_record_t;

/* 播放设备句柄 */
typedef struct audio_play_s audio_play_t;

/* ==================== 录音接口 ==================== */

/* 打开录音设备 */
audio_record_t* audio_record_open(const char *device_name, const audio_config_t *config);

/* 开始录音 */
int audio_record_start(audio_record_t *handle);

/* 停止录音 */
int audio_record_stop(audio_record_t *handle);

/* 读取音频数据 (返回读取的帧数) */
int audio_record_read(audio_record_t *handle, void *buffer, size_t frames);

/* 获取帧大小 (字节) */
size_t audio_record_get_frame_size(audio_record_t *handle);

/* 获取配置参数 */
const audio_config_t* audio_record_get_config(audio_record_t *handle);

/* 关闭录音设备 */
void audio_record_close(audio_record_t *handle);

/* ==================== 播放接口 ==================== */

/* 打开播放设备 */
audio_play_t* audio_play_open(const char *device_name, const audio_config_t *config);

/* 开始播放 */
int audio_play_start(audio_play_t *handle);

/* 停止播放 */
int audio_play_stop(audio_play_t *handle);

/* 写入音频数据 (返回写入的帧数) */
int audio_play_write(audio_play_t *handle, const void *buffer, size_t frames);

/* 获取帧大小 (字节) */
size_t audio_play_get_frame_size(audio_play_t *handle);

/* 获取配置参数 */
const audio_config_t* audio_play_get_config(audio_play_t *handle);

/* 关闭播放设备 */
void audio_play_close(audio_play_t *handle);

/* ==================== 工具函数 ==================== */

/* 列出所有音频设备 */
void audio_list_devices(void);

/* 获取默认录音设备名称 */
const char* audio_get_default_record_device(void);

/* 获取默认播放设备名称 */
const char* audio_get_default_play_device(void);

/* 音频毫秒转帧数 */
size_t audio_ms_to_frames(const audio_config_t *config, uint32_t ms);

/* 音频帧数转毫秒 */
uint32_t audio_frames_to_ms(const audio_config_t *config, size_t frames);

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_AUDIO_H */
