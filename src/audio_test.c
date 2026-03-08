/* 音频测试程序 - 验证录音和播放功能 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <math.h>
#include "audio.h"

static volatile bool g_running = true;

static void signal_handler(int sig) {
    (void)sig;
    g_running = false;
    printf("\n[AUDIO_TEST] Stopping...\n");
}

/* 测试录音功能 */
static int test_record(const char *device, uint32_t duration_ms) {
    audio_record_t *record;
    audio_config_t config = {
        .sample_rate = 16000,
        .channels = 1,
        .bits_per_sample = 16,
        .frame_duration = 20
    };
    int16_t *buffer;
    size_t frames_per_read;
    size_t total_frames = 0;
    size_t max_frames;

    printf("\n=== Testing Record ===\n");
    printf("Device: %s\n", device ? device : "default");
    printf("Sample Rate: %u Hz\n", config.sample_rate);
    printf("Channels: %u\n", config.channels);
    printf("Duration: %u ms\n\n", duration_ms);

    record = audio_record_open(device, &config);
    if (!record) {
        fprintf(stderr, "Failed to open record device\n");
        return -1;
    }

    frames_per_read = audio_ms_to_frames(&config, config.frame_duration);
    max_frames = audio_ms_to_frames(&config, duration_ms);
    buffer = malloc(frames_per_read * config.channels * sizeof(int16_t));

    if (audio_record_start(record) != 0) {
        fprintf(stderr, "Failed to start recording\n");
        audio_record_close(record);
        free(buffer);
        return -1;
    }

    printf("Recording... (Ctrl+C to stop early)\n");

    while (g_running && total_frames < max_frames) {
        int frames = audio_record_read(record, buffer, frames_per_read);
        if (frames < 0) {
            fprintf(stderr, "Read error\n");
            break;
        }

        total_frames += frames;

        /* 计算音量 (简单 RMS) */
        int64_t sum = 0;
        for (int i = 0; i < frames * config.channels; i++) {
            sum += (int64_t)buffer[i] * buffer[i];
        }
        int rms = (int)(sum > 0 ? sqrt(sum / (frames * config.channels)) : 0);

        uint32_t current_ms = audio_frames_to_ms(&config, total_frames);
        printf("\r[%u ms] Level: %4d     ", current_ms, rms);
        fflush(stdout);
    }

    printf("\nRecorded %zu frames (%u ms)\n", total_frames,
           audio_frames_to_ms(&config, total_frames));

    audio_record_stop(record);
    audio_record_close(record);
    free(buffer);

    return 0;
}

/* 测试播放功能 - 生成正弦波测试音 */
static int test_play(const char *device, uint32_t duration_ms) {
    audio_play_t *play;
    audio_config_t config = {
        .sample_rate = 16000,
        .channels = 1,
        .bits_per_sample = 16,
        .frame_duration = 20
    };
    int16_t *buffer;
    size_t frames_per_write;
    size_t total_frames = 0;
    size_t max_frames;
    const int frequency = 440;  /* A4 音符 */

    printf("\n=== Testing Play ===\n");
    printf("Device: %s\n", device ? device : "default");
    printf("Sample Rate: %u Hz\n", config.sample_rate);
    printf("Channels: %u\n", config.channels);
    printf("Duration: %u ms\n", duration_ms);
    printf("Tone: %d Hz\n\n", frequency);

    play = audio_play_open(device, &config);
    if (!play) {
        fprintf(stderr, "Failed to open play device\n");
        return -1;
    }

    frames_per_write = audio_ms_to_frames(&config, config.frame_duration);
    max_frames = audio_ms_to_frames(&config, duration_ms);
    buffer = malloc(frames_per_write * config.channels * sizeof(int16_t));

    /* 生成正弦波测试音 */
    for (size_t i = 0; i < frames_per_write; i++) {
        double t = (double)i / config.sample_rate;
        buffer[i] = (int16_t)(sin(2 * 3.14159 * frequency * t) * 16000);
    }

    if (audio_play_start(play) != 0) {
        fprintf(stderr, "Failed to start playback\n");
        audio_play_close(play);
        free(buffer);
        return -1;
    }

    printf("Playing tone... (Ctrl+C to stop)\n");

    while (g_running && total_frames < max_frames) {
        int frames = audio_play_write(play, buffer, frames_per_write);
        if (frames < 0) {
            fprintf(stderr, "Write error\n");
            break;
        }

        total_frames += frames;

        uint32_t current_ms = audio_frames_to_ms(&config, total_frames);
        printf("\r[%u / %u ms]     ", current_ms, duration_ms);
        fflush(stdout);

        /* 避免播放过快 */
        usleep(config.frame_duration * 1000);
    }

    printf("\nPlayed %zu frames\n", total_frames);

    audio_play_stop(play);
    audio_play_close(play);
    free(buffer);

    return 0;
}

/* 列出可用设备 */
static void test_list_devices(void) {
    printf("\n");
    audio_list_devices();
    printf("Default Record: %s\n", audio_get_default_record_device());
    printf("Default Play: %s\n\n", audio_get_default_play_device());
}

int main(int argc, char *argv[]) {
    const char *device = NULL;
    uint32_t duration_ms = 3000;  /* 默认 3 秒 */
    int test_mode = 0;  /* 0=loopback, 1=record only, 2=play only */

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    printf("=== Audio Test Program ===\n");

    /* 解析参数 */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            device = argv[++i];
        } else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) {
            duration_ms = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-record") == 0) {
            test_mode = 1;
        } else if (strcmp(argv[i], "-play") == 0) {
            test_mode = 2;
        } else if (strcmp(argv[i], "-list") == 0) {
            test_list_devices();
            return 0;
        } else if (strcmp(argv[i], "-help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: %s [OPTIONS]\n", argv[0]);
            printf("Options:\n");
            printf("  -d <device>    Audio device (default: 'default')\n");
            printf("  -t <ms>        Test duration in milliseconds (default: 3000)\n");
            printf("  -record        Test record only\n");
            printf("  -play          Test play only\n");
            printf("  -list          List available devices\n");
            printf("  -help, -h      Show this help\n");
            return 0;
        }
    }

    /* 如果没有指定测试模式，默认回环测试 */
    if (test_mode == 0) {
        printf("\nRunning loopback test (record + play)...\n");
        test_record(device, duration_ms);
        g_running = true;
        test_play(device, duration_ms);
    } else if (test_mode == 1) {
        test_record(device, duration_ms);
    } else {
        test_play(device, duration_ms);
    }

    printf("\n=== Test Complete ===\n");
    return 0;
}
