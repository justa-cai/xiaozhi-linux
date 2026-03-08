/* WebRTC 音频处理测试程序 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <math.h>
#include "audio.h"
#include "webrtc_audio.h"

static volatile bool g_running = true;

static void signal_handler(int sig) {
    (void)sig;
    g_running = false;
    printf("\n[WEBRTC_TEST] Stopping...\n");
}

/* VAD 回调函数 */
static void vad_callback(webrtc_vad_event_t event, void *user_data) {
    const char *event_str = (event == WEBRTC_VAD_SPEECH) ? "SPEECH" : "SILENCE";
    int *counter = (int*)user_data;

    if (event == WEBRTC_VAD_SPEECH) {
        (*counter)++;
        printf("[VAD] %s (speech count: %d)\n", event_str, *counter);
    }
}

/* 生成带噪声的正弦波测试信号 */
static void generate_test_signal(int16_t *buffer, int samples, int sample_rate) {
    /* 主信号 - 440Hz 正弦波 */
    for (int i = 0; i < samples; i++) {
        double t = (double)i / sample_rate;
        buffer[i] = (int16_t)(sin(2 * 3.14159 * 440 * t) * 8000);
    }

    /* 添加随机噪声 */
    for (int i = 0; i < samples; i++) {
        int noise = (rand() % 2000) - 1000;
        buffer[i] += noise;
    }
}

/* 测试基本处理功能 */
static int test_basic_processing(void) {
    webrtc_audio_processor_t *processor;
    webrtc_audio_config_t config;
    int16_t *input_buffer;
    int16_t *output_buffer;
    int frame_size;
    int speech_counter = 0;

    printf("\n=== WebRTC Audio Processing Test ===\n\n");

    /* 获取默认配置 */
    webrtc_audio_get_default_config(&config, 16000, 1);
    config.vad_callback = vad_callback;
    config.vad_user_data = &speech_counter;

    /* 创建处理器 */
    processor = webrtc_audio_processor_create(&config);
    if (!processor) {
        fprintf(stderr, "Failed to create processor\n");
        return -1;
    }

    frame_size = webrtc_audio_get_frame_size(processor);
    printf("Frame size: %d samples\n\n", frame_size);

    /* 分配缓冲区 */
    input_buffer = malloc(frame_size * sizeof(int16_t));
    output_buffer = malloc(frame_size * sizeof(int16_t));

    printf("Processing 20 frames...\n");

    /* 处理多帧 */
    for (int i = 0; i < 20 && g_running; i++) {
        /* 交替生成有语音和无语音的信号 */
        if (i % 4 < 2) {
            /* 语音信号 (440Hz 正弦波 + 噪声) */
            generate_test_signal(input_buffer, frame_size, 16000);
        } else {
            /* 静音 + 低噪声 */
            memset(input_buffer, 0, frame_size * sizeof(int16_t));
            for (int j = 0; j < frame_size; j++) {
                input_buffer[j] = (rand() % 200) - 100;
            }
        }

        /* 处理音频 */
        int processed = webrtc_audio_process_mic(processor,
                                                   input_buffer, frame_size,
                                                   NULL, 0,
                                                   output_buffer);
        if (processed < 0) {
            fprintf(stderr, "Processing failed at frame %d\n", i);
            break;
        }

        /* 获取 VAD 状态 */
        webrtc_vad_event_t vad_state = webrtc_audio_get_vad_state(processor);
        printf("Frame %2d: %d samples processed, VAD: %s\n",
               i, processed,
               (vad_state == WEBRTC_VAD_SPEECH) ? "SPEECH" : "SILENCE");

        usleep(10000);  /* 10ms 延迟 */
    }

    printf("\nTotal speech detections: %d\n", speech_counter);

    /* 清理 */
    free(input_buffer);
    free(output_buffer);
    webrtc_audio_processor_destroy(processor);

    printf("\nTest complete!\n");
    return 0;
}

/* 测试配置验证 */
static void test_config_validation(void) {
    webrtc_audio_config_t config;

    printf("\n=== Configuration Validation Test ===\n\n");

    /* 有效配置 */
    webrtc_audio_get_default_config(&config, 16000, 1);
    printf("Default config (16000 Hz, 1 ch): %s\n",
           webrtc_audio_is_config_valid(&config) ? "Valid" : "Invalid");

    /* 无效采样率 */
    config.sample_rate = 1000;
    printf("1000 Hz: %s\n",
           webrtc_audio_is_config_valid(&config) ? "Valid" : "Invalid");

    /* 有效采样率 */
    config.sample_rate = 48000;
    printf("48000 Hz: %s\n",
           webrtc_audio_is_config_valid(&config) ? "Valid" : "Invalid");

    /* AEC 和 AECM 同时启用 */
    webrtc_audio_get_default_config(&config, 16000, 1);
    config.aec_enabled = true;
    config.aecm_enabled = true;
    printf("AEC + AECM both enabled: %s\n",
           webrtc_audio_is_config_valid(&config) ? "Valid" : "Invalid");

    printf("\nSupported frame sizes: ");
    int count;
    const int *sizes = webrtc_audio_get_supported_frame_sizes(&count);
    for (int i = 0; i < count; i++) {
        printf("%d ", sizes[i]);
    }
    printf("\n");
}

/* 测试实时音频处理 (需要麦克风) */
static int test_realtime_audio(const char *device) {
    audio_record_t *mic;
    webrtc_audio_processor_t *processor;
    webrtc_audio_config_t config;
    int16_t *buffer;
    int frame_size;
    int speech_counter = 0;

    printf("\n=== Realtime Audio Test ===\n");
    printf("Device: %s\n\n", device ? device : "default");

    /* 打开麦克风 */
    audio_config_t audio_config = {
        .sample_rate = 16000,
        .channels = 1,
        .bits_per_sample = 16,
        .frame_duration = 20
    };

    mic = audio_record_open(device, &audio_config);
    if (!mic) {
        fprintf(stderr, "Failed to open microphone\n");
        return -1;
    }

    /* 创建处理器 */
    webrtc_audio_get_default_config(&config, 16000, 1);
    config.vad_callback = vad_callback;
    config.vad_user_data = &speech_counter;

    processor = webrtc_audio_processor_create(&config);
    if (!processor) {
        fprintf(stderr, "Failed to create processor\n");
        audio_record_close(mic);
        return -1;
    }

    frame_size = webrtc_audio_get_frame_size(processor);
    buffer = malloc(frame_size * sizeof(int16_t));

    if (audio_record_start(mic) != 0) {
        fprintf(stderr, "Failed to start recording\n");
        free(buffer);
        webrtc_audio_processor_destroy(processor);
        audio_record_close(mic);
        return -1;
    }

    printf("Recording... (Ctrl+C to stop)\n");
    printf("VAD events will be displayed below:\n\n");

    /* 录制并处理 */
    while (g_running) {
        int frames = audio_record_read(mic, buffer, frame_size);
        if (frames < 0) {
            break;
        }

        if (frames > 0) {
            int16_t output[frame_size];
            webrtc_audio_process_mic(processor, buffer, frames, NULL, 0, output);
        }
    }

    printf("\nTotal speech detections: %d\n", speech_counter);

    /* 清理 */
    free(buffer);
    audio_record_stop(mic);
    audio_record_close(mic);
    webrtc_audio_processor_destroy(processor);

    return 0;
}

int main(int argc, char *argv[]) {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    printf("=== WebRTC Audio Test Program ===\n");

    /* 解析参数 */
    const char *device = NULL;
    int test_mode = 0;  /* 0=basic, 1=config, 2=realtime */

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            device = argv[++i];
        } else if (strcmp(argv[i], "-config") == 0) {
            test_mode = 1;
        } else if (strcmp(argv[i], "-realtime") == 0) {
            test_mode = 2;
        } else if (strcmp(argv[i], "-help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: %s [OPTIONS]\n", argv[0]);
            printf("Options:\n");
            printf("  -d <device>    Audio device (default: 'default')\n");
            printf("  -config        Test configuration validation\n");
            printf("  -realtime      Test realtime audio processing\n");
            printf("  -help, -h      Show this help\n");
            return 0;
        }
    }

    if (test_mode == 0) {
        return test_basic_processing();
    } else if (test_mode == 1) {
        test_config_validation();
        return 0;
    } else {
        return test_realtime_audio(device);
    }
}
