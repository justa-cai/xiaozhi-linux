#include "audio.h"
#include <stdio.h>
#include <alsa/asoundlib.h>

/* ==================== 工具函数实现 ==================== */

void audio_list_devices(void) {
    void **hints, **n;
    char *name, *desc, *io;

    if (snd_device_name_hint(-1, "pcm", &hints) < 0) {
        fprintf(stderr, "[AUDIO] Cannot enumerate devices\n");
        return;
    }

    printf("\n=== Audio Devices ===\n");

    n = hints;
    while (*n != NULL) {
        name = snd_device_name_get_hint(*n, "NAME");
        desc = snd_device_name_get_hint(*n, "DESC");
        io = snd_device_name_get_hint(*n, "IOID");

        if (name && (!io || strcmp(io, "Input") == 0 || strcmp(io, "Output") == 0)) {
            printf("  Device: %s\n", name);
            if (desc) {
                /* 替换换行符 */
                char *p = desc;
                while (*p) {
                    if (*p == '\n') *p = ' ';
                    p++;
                }
                printf("    Desc: %s\n", desc);
            }
            if (io) printf("    Type: %s\n", io);
            printf("\n");
        }

        if (name) free(name);
        if (desc) free(desc);
        if (io) free(io);
        n++;
    }

    snd_device_name_free_hint(hints);
}

const char* audio_get_default_record_device(void) {
    return "default";
}

const char* audio_get_default_play_device(void) {
    return "default";
}

size_t audio_ms_to_frames(const audio_config_t *config, uint32_t ms) {
    if (!config) return 0;
    return (config->sample_rate * ms) / 1000;
}

uint32_t audio_frames_to_ms(const audio_config_t *config, size_t frames) {
    if (!config || config->sample_rate == 0) return 0;
    return (uint32_t)((frames * 1000) / config->sample_rate);
}
