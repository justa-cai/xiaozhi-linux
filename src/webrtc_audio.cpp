#include "webrtc_audio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* WebRTC Audio Processing C++ 头文件 */
#include "modules/audio_processing/include/audio_processing.h"
#include "modules/audio_processing/include/config.h"
#include "api/audio/echo_control.h"

/* 使用 C++ 链接 */
extern "C" {

/* 处理器结构 */
struct webrtc_audio_processor_s {
    webrtc_audio_config_t config;
    int frame_size;
    webrtc::AudioProcessing *apm;

    /* VAD 状态 */
    webrtc_vad_event_t current_vad_state;
    webrtc_vad_callback_t vad_callback;
    void *vad_user_data;

    /* 缓冲区 (用于 ProcessStream) */
    int16_t *process_buffer;
};

/* 支持的帧大小 (样本数 @ 48kHz) */
static const int supported_frame_sizes[] = { 480, 960, 1440, 2880 };
static const int num_supported_frame_sizes = 4;

/* ==================== 初始化/清理实现 ==================== */

webrtc_audio_processor_t* webrtc_audio_processor_create(const webrtc_audio_config_t *config) {
    if (!config || !webrtc_audio_is_config_valid(config)) {
        fprintf(stderr, "[WEBRTC_AUDIO] Invalid configuration\n");
        return NULL;
    }

    webrtc_audio_processor_t *processor = new webrtc_audio_processor_t();
    if (!processor) return NULL;

    memset(processor, 0, sizeof(webrtc_audio_processor_t));
    memcpy(&processor->config, config, sizeof(webrtc_audio_config_t));
    processor->frame_size = (config->sample_rate * config->frame_size_ms) / 1000;
    processor->vad_callback = config->vad_callback;
    processor->vad_user_data = config->vad_user_data;
    processor->current_vad_state = WEBRTC_VAD_SILENCE;

    /* 分配处理缓冲区 */
    processor->process_buffer = new int16_t[processor->frame_size * config->channels];

    /* 创建 WebRTC AudioProcessing */
    webrtc::AudioProcessingBuilder apm_builder;
    processor->apm = apm_builder.Create();

    if (!processor->apm) {
        fprintf(stderr, "[WEBRTC_AUDIO] Failed to create AudioProcessing\n");
        delete[] processor->process_buffer;
        delete processor;
        return NULL;
    }

    /* 配置音频处理 */
    webrtc::AudioProcessing::Config apm_config;

    /* 回声消除配置 */
    apm_config.echo_canceller.enabled = config->aec_enabled;
    apm_config.echo_canceller.mobile_mode = config->aecm_enabled;

    /* 噪声抑制配置 */
    if (config->ns_enabled) {
        switch (config->ns_level) {
            case 0:
                apm_config.noise_suppression.level = webrtc::AudioProcessing::Config::NoiseSuppression::kLow;
                break;
            case 1:
                apm_config.noise_suppression.level = webrtc::AudioProcessing::Config::NoiseSuppression::kModerate;
                break;
            case 2:
                apm_config.noise_suppression.level = webrtc::AudioProcessing::Config::NoiseSuppression::kHigh;
                break;
            case 3:
                apm_config.noise_suppression.level = webrtc::AudioProcessing::Config::NoiseSuppression::kVeryHigh;
                break;
        }
        apm_config.noise_suppression.enabled = true;
    }

    /* 增益控制配置 */
    apm_config.gain_controller1.enabled = config->agc_enabled;
    apm_config.gain_controller1.analog_level_minimum = 0;
    apm_config.gain_controller1.analog_level_maximum = 255;
    if (config->agc_mode == WEBRTC_AGC_MODE_ADAPTIVE) {
        apm_config.gain_controller1.mode = webrtc::AudioProcessing::Config::GainController1::kAdaptiveAnalog;
    } else {
        apm_config.gain_controller1.mode = webrtc::AudioProcessing::Config::GainController1::kFixedDigital;
    }

    /* VAD 配置 */
    apm_config.voice_detection.enabled = config->vad_enabled;

    /* 应用配置 */
    processor->apm->ApplyConfig(apm_config);

    /* 初始化流配置 */
    webrtc::StreamConfig stream_config(config->sample_rate, processor->frame_size, false);
    webrtc::ProcessingConfig processing_config = {
        stream_config, stream_config, stream_config, stream_config
    };

    if (processor->apm->Initialize(processing_config) != 0) {
        fprintf(stderr, "[WEBRTC_AUDIO] Failed to initialize AudioProcessing\n");
        delete[] processor->process_buffer;
        delete processor->apm;
        delete processor;
        return NULL;
    }

    printf("[WEBRTC_AUDIO] Created with full WebRTC support\n");
    printf("[WEBRTC_AUDIO] Sample Rate: %d Hz, Channels: %d, Frame: %d ms\n",
           config->sample_rate, config->channels, config->frame_size_ms);
    printf("[WEBRTC_AUDIO] AEC: %s, NS: %s, AGC: %s, VAD: %s\n",
           config->aec_enabled ? "enabled" : "disabled",
           config->ns_enabled ? "enabled" : "disabled",
           config->agc_enabled ? "enabled" : "disabled",
           config->vad_enabled ? "enabled" : "disabled");

    return processor;
}

void webrtc_audio_processor_destroy(webrtc_audio_processor_t *processor) {
    if (!processor) return;

    if (processor->process_buffer) delete[] processor->process_buffer;

    /* AudioProcessing 是引用计数对象，调用 Release */
    if (processor->apm) {
        processor->apm->Release();
    }

    delete processor;
}

/* ==================== 音频处理实现 ==================== */

int webrtc_audio_process_mic(webrtc_audio_processor_t *processor,
                              const int16_t *mic_data,
                              int mic_samples,
                              const int16_t *far_data,
                              int far_samples,
                              int16_t *output) {
    if (!processor || !processor->apm || !mic_data || !output) {
        return -1;
    }

    if (mic_samples != processor->frame_size) {
        fprintf(stderr, "[WEBRTC_AUDIO] Invalid mic frame size: %d (expected %d)\n",
                mic_samples, processor->frame_size);
        return -1;
    }

    int channels = processor->config.channels;
    int frame_size = processor->frame_size;

    /* 复制输入数据到处理缓冲区 */
    memcpy(processor->process_buffer, mic_data, frame_size * channels * sizeof(int16_t));

    /* 处理音频流 - 使用 int16 交错版本 */
    webrtc::StreamConfig stream_config(processor->config.sample_rate, channels, false);

    int result = processor->apm->ProcessStream(
        processor->process_buffer,
        stream_config,
        stream_config,
        processor->process_buffer
    );

    if (result != 0) {
        fprintf(stderr, "[WEBRTC_AUDIO] ProcessStream error: %d\n", result);
        return -1;
    }

    /* 复制处理后的数据到输出 */
    memcpy(output, processor->process_buffer, frame_size * channels * sizeof(int16_t));

    /* 检查 VAD 状态 */
    if (processor->config.vad_enabled) {
        bool has_voice = processor->apm->GetStatistics().voice_detected.value_or(false);
        webrtc_vad_event_t new_state = has_voice ? WEBRTC_VAD_SPEECH : WEBRTC_VAD_SILENCE;

        if (new_state != processor->current_vad_state) {
            processor->current_vad_state = new_state;
            if (processor->vad_callback) {
                processor->vad_callback(new_state, processor->vad_user_data);
            }
        }
    }

    return frame_size;
}

int webrtc_audio_process_mic_float(webrtc_audio_processor_t *processor,
                                    const float *mic_data,
                                    int mic_samples,
                                    const float *far_data,
                                    int far_samples,
                                    float *output) {
    (void)processor; (void)mic_data; (void)mic_samples;
    (void)far_data; (void)far_samples; (void)output;
    fprintf(stderr, "[WEBRTC_AUDIO] Float processing not implemented\n");
    return -1;
}

int webrtc_audio_process_far(webrtc_audio_processor_t *processor,
                              const int16_t *far_data,
                              int far_samples) {
    if (!processor || !processor->apm || !far_data) {
        return -1;
    }

    if (far_samples != processor->frame_size) {
        fprintf(stderr, "[WEBRTC_AUDIO] Invalid far frame size: %d (expected %d)\n",
                far_samples, processor->frame_size);
        return -1;
    }

    int channels = processor->config.channels;
    int frame_size = processor->frame_size;

    /* 复制远端数据到处理缓冲区 */
    memcpy(processor->process_buffer, far_data, frame_size * channels * sizeof(int16_t));

    /* 处理反向音频流 (用于 AEC) */
    webrtc::StreamConfig stream_config(processor->config.sample_rate, channels, false);

    int result = processor->apm->ProcessReverseStream(
        processor->process_buffer,
        stream_config,
        stream_config,
        processor->process_buffer
    );

    if (result != 0) {
        fprintf(stderr, "[WEBRTC_AUDIO] ProcessReverseStream error: %d\n", result);
        return -1;
    }

    return far_samples;
}

int webrtc_audio_process_far_float(webrtc_audio_processor_t *processor,
                                    const float *far_data,
                                    int far_samples) {
    (void)processor; (void)far_data; (void)far_samples;
    return -1;
}

/* ==================== AEC 控制实现 ==================== */

int webrtc_audio_set_aec_delay(webrtc_audio_processor_t *processor, int delay_samples) {
    if (!processor) return -1;
    (void)delay_samples;
    /* WebRTC 会自动估计延迟 */
    return 0;
}

int webrtc_audio_get_aec_delay(webrtc_audio_processor_t *processor) {
    if (!processor) return -1;
    /* 获取统计信息中的延迟 */
    return 0;
}

int webrtc_audio_enable_aec(webrtc_audio_processor_t *processor, bool enable) {
    if (!processor) return -1;

    processor->config.aec_enabled = enable;

    webrtc::AudioProcessing::Config config = processor->apm->GetConfig();
    config.echo_canceller.enabled = enable;
    processor->apm->ApplyConfig(config);

    printf("[WEBRTC_AUDIO] AEC %s\n", enable ? "enabled" : "disabled");
    return 0;
}

/* ==================== VAD 控制实现 ==================== */

webrtc_vad_event_t webrtc_audio_get_vad_state(webrtc_audio_processor_t *processor) {
    if (!processor) return WEBRTC_VAD_ERROR;
    return processor->current_vad_state;
}

int webrtc_audio_enable_vad(webrtc_audio_processor_t *processor, bool enable) {
    if (!processor) return -1;

    processor->config.vad_enabled = enable;

    webrtc::AudioProcessing::Config config = processor->apm->GetConfig();
    config.voice_detection.enabled = enable;
    processor->apm->ApplyConfig(config);

    printf("[WEBRTC_AUDIO] VAD %s\n", enable ? "enabled" : "disabled");
    return 0;
}

int webrtc_audio_set_vad_callback(webrtc_audio_processor_t *processor,
                                   webrtc_vad_callback_t callback,
                                   void *user_data) {
    if (!processor) return -1;

    processor->vad_callback = callback;
    processor->vad_user_data = user_data;
    return 0;
}

webrtc_vad_event_t webrtc_audio_detect_vad(webrtc_audio_processor_t *processor,
                                            const int16_t *audio_data,
                                            int samples) {
    if (!processor || !audio_data) {
        return WEBRTC_VAD_ERROR;
    }

    int16_t output[samples];
    webrtc_audio_process_mic(processor, audio_data, samples, NULL, 0, output);
    return processor->current_vad_state;
}

/* ==================== 状态查询实现 ==================== */

const webrtc_audio_config_t* webrtc_audio_get_config(webrtc_audio_processor_t *processor) {
    if (!processor) return NULL;
    return &processor->config;
}

int webrtc_audio_get_frame_size(webrtc_audio_processor_t *processor) {
    if (!processor) return -1;
    return processor->frame_size;
}

void webrtc_audio_processor_reset(webrtc_audio_processor_t *processor) {
    if (!processor) return;

    /* 重新初始化 */
    webrtc::StreamConfig stream_config(processor->config.sample_rate, processor->frame_size, false);
    webrtc::ProcessingConfig processing_config = {
        stream_config, stream_config, stream_config, stream_config
    };

    processor->apm->Initialize(processing_config);
    processor->current_vad_state = WEBRTC_VAD_SILENCE;
}

/* ==================== 工具函数实现 ==================== */

void webrtc_audio_get_default_config(webrtc_audio_config_t *config, int sample_rate, int channels) {
    if (!config) return;

    memset(config, 0, sizeof(webrtc_audio_config_t));

    config->sample_rate = sample_rate;
    config->channels = channels;
    config->frame_size_ms = 20;

    /* AEC 配置 */
    config->aec_enabled = true;
    config->aec_suppression_level = 1;
    config->aecm_enabled = false;

    /* NS 配置 */
    config->ns_enabled = true;
    config->ns_level = WEBRTC_NS_LEVEL_MODERATE;

    /* AGC 配置 */
    config->agc_enabled = true;
    config->agc_mode = WEBRTC_AGC_MODE_ADAPTIVE;
    config->agc_target_level = 20;

    /* VAD 配置 */
    config->vad_enabled = true;
    config->vad_frame_size_ms = 30;
    config->vad_likelihood = 2;
    config->vad_callback = NULL;
    config->vad_user_data = NULL;
}

int webrtc_audio_get_min_frame_size(void) {
    return supported_frame_sizes[0];
}

const int* webrtc_audio_get_supported_frame_sizes(int *count) {
    if (count) *count = num_supported_frame_sizes;
    return supported_frame_sizes;
}

bool webrtc_audio_is_config_valid(const webrtc_audio_config_t *config) {
    if (!config) return false;

    if (config->sample_rate < WEBRTC_MIN_SAMPLE_RATE ||
        config->sample_rate > WEBRTC_MAX_SAMPLE_RATE) {
        return false;
    }

    if (config->channels < WEBRTC_MIN_CHANNELS ||
        config->channels > WEBRTC_MAX_CHANNELS) {
        return false;
    }

    if (config->frame_size_ms < WEBRTC_MIN_FRAME_MS ||
        config->frame_size_ms > WEBRTC_MAX_FRAME_MS) {
        return false;
    }

    /* AEC 和 AECM 不能同时启用 */
    if (config->aec_enabled && config->aecm_enabled) {
        return false;
    }

    return true;
}

} /* extern "C" */
