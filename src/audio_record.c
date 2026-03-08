#include "audio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <alsa/asoundlib.h>

#define DEFAULT_SAMPLE_RATE 16000
#define DEFAULT_CHANNELS 1
#define DEFAULT_BITS 16

/* 录音设备结构 */
struct audio_record_s {
    snd_pcm_t *pcm;
    audio_config_t config;
    size_t frame_size;
    char device_name[64];
};

/* 设置 ALSA 硬件参数 */
static int set_hw_params(snd_pcm_t *pcm, const audio_config_t *config, size_t *frame_size_out) {
    snd_pcm_hw_params_t *hw_params;
    int err;
    snd_pcm_uframes_t buffer_size;
    snd_pcm_uframes_t period_size;

    err = snd_pcm_hw_params_malloc(&hw_params);
    if (err < 0) return err;

    err = snd_pcm_hw_params_any(pcm, hw_params);
    if (err < 0) goto error;

    err = snd_pcm_hw_params_set_access(pcm, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED);
    if (err < 0) goto error;

    snd_pcm_format_t format = SND_PCM_FORMAT_S16;
    err = snd_pcm_hw_params_set_format(pcm, hw_params, format);
    if (err < 0) goto error;

    err = snd_pcm_hw_params_set_channels(pcm, hw_params, config->channels);
    if (err < 0) goto error;

    unsigned int rate = config->sample_rate;
    err = snd_pcm_hw_params_set_rate_near(pcm, hw_params, &rate, 0);
    if (err < 0) goto error;

    /* 设置缓冲区大小 (约 100ms) */
    snd_pcm_uframes_t buffer_frames = (rate * config->channels * 100) / 1000;
    err = snd_pcm_hw_params_set_buffer_size_near(pcm, hw_params, &buffer_frames);
    if (err < 0) goto error;

    /* 设置周期大小 (约 20ms) */
    snd_pcm_uframes_t period_frames = (rate * config->channels * config->frame_duration) / 1000;
    err = snd_pcm_hw_params_set_period_size_near(pcm, hw_params, &period_frames, 0);
    if (err < 0) goto error;

    err = snd_pcm_hw_params(pcm, hw_params);
    if (err < 0) goto error;

    /* 获取实际配置 */
    snd_pcm_hw_params_get_period_size(hw_params, &period_size, 0);
    snd_pcm_hw_params_get_buffer_size(hw_params, &buffer_size);

    *frame_size_out = period_size * config->channels * 2;  /* 16-bit = 2 bytes */

    snd_pcm_hw_params_free(hw_params);
    return 0;

error:
    snd_pcm_hw_params_free(hw_params);
    return err;
}

/* ==================== 录音接口实现 ==================== */

audio_record_t* audio_record_open(const char *device_name, const audio_config_t *config) {
    audio_record_t *handle;
    int err;

    if (!device_name) device_name = "default";

    handle = calloc(1, sizeof(audio_record_t));
    if (!handle) return NULL;

    strncpy(handle->device_name, device_name, sizeof(handle->device_name) - 1);

    /* 设置默认配置 */
    if (config) {
        memcpy(&handle->config, config, sizeof(audio_config_t));
    } else {
        handle->config.sample_rate = DEFAULT_SAMPLE_RATE;
        handle->config.channels = DEFAULT_CHANNELS;
        handle->config.bits_per_sample = DEFAULT_BITS;
        handle->config.frame_duration = 20;
    }

    /* 打开 PCM 设备 */
    err = snd_pcm_open(&handle->pcm, device_name, SND_PCM_STREAM_CAPTURE, 0);
    if (err < 0) {
        fprintf(stderr, "[AUDIO_RECORD] Cannot open device %s: %s\n", device_name, snd_strerror(err));
        free(handle);
        return NULL;
    }

    /* 设置硬件参数 */
    err = set_hw_params(handle->pcm, &handle->config, &handle->frame_size);
    if (err < 0) {
        fprintf(stderr, "[AUDIO_RECORD] Cannot set hardware parameters: %s\n", snd_strerror(err));
        snd_pcm_close(handle->pcm);
        free(handle);
        return NULL;
    }

    printf("[AUDIO_RECORD] Opened: %s, %u Hz, %u ch, %u ms/frame\n",
           device_name, handle->config.sample_rate,
           handle->config.channels, handle->config.frame_duration);

    return handle;
}

int audio_record_start(audio_record_t *handle) {
    if (!handle || !handle->pcm) return -1;
    int err = snd_pcm_prepare(handle->pcm);
    if (err < 0) {
        fprintf(stderr, "[AUDIO_RECORD] Cannot prepare interface: %s\n", snd_strerror(err));
        return -1;
    }
    return 0;
}

int audio_record_stop(audio_record_t *handle) {
    if (!handle || !handle->pcm) return -1;
    /* 使用 drop 而不是 drain，避免阻塞 */
    snd_pcm_drop(handle->pcm);
    return 0;
}

int audio_record_read(audio_record_t *handle, void *buffer, size_t frames) {
    if (!handle || !handle->pcm || !buffer) return -1;

    snd_pcm_sframes_t ret = snd_pcm_readi(handle->pcm, buffer, frames);
    if (ret < 0) {
        if (ret == -EPIPE) {
            /* Buffer overrun */
            fprintf(stderr, "[AUDIO_RECORD] Buffer overrun\n");
            snd_pcm_prepare(handle->pcm);
        } else {
            fprintf(stderr, "[AUDIO_RECORD] Read error: %s\n", snd_strerror(ret));
        }
        return -1;
    }
    return (int)ret;
}

size_t audio_record_get_frame_size(audio_record_t *handle) {
    if (!handle) return 0;
    return handle->frame_size;
}

const audio_config_t* audio_record_get_config(audio_record_t *handle) {
    if (!handle) return NULL;
    return &handle->config;
}

void audio_record_close(audio_record_t *handle) {
    if (!handle) return;

    if (handle->pcm) {
        snd_pcm_drain(handle->pcm);
        snd_pcm_close(handle->pcm);
    }
    free(handle);
}
