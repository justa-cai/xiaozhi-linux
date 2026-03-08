#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <curl/curl.h>
#include <termios.h>
#include <fcntl.h>
#include <ctype.h>
#include <sys/select.h>
#include <openssl/ssl.h>
#include "cJSON.h"

#include "websocket.h"
#include "device.h"
#include "ota.h"
#include "message.h"
#include "audio.h"
#include "opus.h"
#include "webrtc_audio.h"
#include "types.h"

/* 全局应用 */
static application_t g_app;

/* 信号处理 */
static void signal_handler(int sig) {
    if (sig == SIGINT || sig == SIGTERM) {
        printf("\n[MAIN] Shutting down...\n");
        g_app.running = false;
    }
}

/* ==================== 键盘控制 ==================== */

static struct termios g_orig_termios;

/* 初始化非阻塞键盘输入 */
static void init_keyboard(void) {
    struct termios term;

    /* 保存原始设置 */
    if (tcgetattr(STDIN_FILENO, &g_orig_termios) != 0) {
        perror("[KEY] tcgetattr failed");
        return;
    }

    /* 设置为非规范模式，无回显 */
    term = g_orig_termios;
    term.c_lflag &= ~(ICANON | ECHO | ECHOE | ECHOK | ECHONL);
    term.c_cc[VMIN] = 0;   /* 非阻塞 */
    term.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &term) != 0) {
        perror("[KEY] tcsetattr failed");
        return;
    }

    /* 设置 stdin 为非阻塞 */
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (flags == -1) {
        perror("[KEY] fcntl F_GETFL failed");
    } else {
        fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
    }

    /* 刷新 stdin 缓冲区 */
    fflush(stdin);

    printf("[KEY] Keyboard initialized (non-blocking mode)\n");
}

/* 恢复键盘设置 */
static void restore_keyboard(void) {
    tcsetattr(STDIN_FILENO, TCSANOW, &g_orig_termios);

    /* 恢复 stdin 为阻塞 */
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (flags != -1) {
        fcntl(STDIN_FILENO, F_SETFL, flags & ~O_NONBLOCK);
    }
}

/* 尝试读取一个按键 (非阻塞)
 * 返回值: 按键字符，如果没有按键则返回 -1
 */
static int try_get_key(void) {
    unsigned char ch;
    ssize_t n;

    n = read(STDIN_FILENO, &ch, 1);
    if (n > 0) {
        printf("[KEY] Key pressed: %c (0x%02x)\n", isprint(ch) ? ch : '?', ch);
        return (int)ch;
    }

    return -1;
}

/* 打印按键提示 */
static void print_key_help(void) {
    printf("\n");
    printf("╔══════════════════════════════════════════╗\n");
    printf("║         Keyboard Controls                ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  [F] - Start Listening (Listen Start)    ║\n");
    printf("║  [S] - Stop Listening (Listen Stop)      ║\n");
    printf("║  [X] - Exit Program                      ║\n");
    printf("║  [Q] - Quit Program                      ║\n");
    printf("╚══════════════════════════════════════════╝\n");
    printf("\n");
}

/* 前向声明 */
static int start_listening(listen_mode_t mode);
static int stop_listening(void);

/* 检查 WebSocket 是否有数据可读 (非阻塞) */
static int ws_has_data(websocket_connection_t *ws) {
    if (!ws) return 0;

    /* 获取 TLS 连接的 socket 文件描述符 */
    tls_connection_t *tls = &ws->tls;
    if (!tls->connected) return 0;

    int sock_fd = SSL_get_fd(tls->ssl);
    if (sock_fd < 0) return 0;

    /* 使用 select 检查是否有数据可读 */
    fd_set readfds;
    struct timeval timeout;

    FD_ZERO(&readfds);
    FD_SET(sock_fd, &readfds);

    timeout.tv_sec = 0;
    timeout.tv_usec = 0;  /* 立即返回 */

    int ret = select(sock_fd + 1, &readfds, NULL, NULL, &timeout);
    if (ret > 0 && FD_ISSET(sock_fd, &readfds)) {
        return 1;  /* 有数据可读 */
    }

    return 0;  /* 没有数据 */
}

/* 处理按键命令 */
static void handle_key_command(int ch) {
    if (ch == 'f' || ch == 'F') {
        printf("\n[KEY] F pressed - Starting listening...\n");
        if (!g_app.is_listening && g_app.state >= STATE_CONNECTED) {
            start_listening(LISTEN_MODE_MANUAL);
        } else if (g_app.is_listening) {
            printf("[KEY] Already listening\n");
        } else {
            printf("[KEY] Not connected yet\n");
        }

    } else if (ch == 's' || ch == 'S') {
        printf("\n[KEY] S pressed - Stopping listening...\n");
        if (g_app.is_listening) {
            stop_listening();
        } else {
            printf("[KEY] Not listening\n");
        }

    } else if (ch == 'x' || ch == 'X') {
        printf("\n[KEY] X pressed - Exiting program...\n");
        g_app.running = false;

    } else if (ch == 'q' || ch == 'Q') {
        printf("\n[KEY] Q pressed - Quitting...\n");
        g_app.running = false;
    }
}

/* 获取当前时间戳 (毫秒) */
static uint64_t get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* 状态转换 */
static void set_state(app_state_t new_state) {
    if (g_app.state == new_state) return;

    const char *state_names[] = {
        "IDLE", "CONNECTING", "CONNECTED", "LISTENING", "SPEAKING"
    };

    printf("[MAIN] State: %s -> %s\n", state_names[g_app.state], state_names[new_state]);
    g_app.state = new_state;
}

/* VAD 回调 */
static void vad_callback(webrtc_vad_event_t event, void *user_data) {
    (void)user_data;
    if (event == WEBRTC_VAD_SPEECH) {
        printf("[VAD] Speech detected\n");
    } else {
        printf("[VAD] Silence detected\n");
    }
}

/* 录音线程 */
static void* recording_thread(void *arg) {
    (void)arg;
    audio_record_t *mic = (audio_record_t *)g_app.audio_record;
    webrtc_audio_processor_t *webrtc = (webrtc_audio_processor_t *)g_app.webrtc_proc;
    xz_opus_encoder_t *opus = (xz_opus_encoder_t *)g_app.opus_encoder;
    websocket_connection_t *ws = (websocket_connection_t *)g_app.ws_conn;

    audio_config_t audio_config;
    memcpy(&audio_config, audio_record_get_config(mic), sizeof(audio_config_t));

    /* 计算帧大小 */
    size_t frame_samples = audio_ms_to_frames(&audio_config, audio_config.frame_duration);
    size_t frame_bytes = frame_samples * audio_config.channels * sizeof(int16_t);

    /* 获取 WebRTC 帧大小 */
    int webrtc_frame_size = webrtc_audio_get_frame_size(webrtc);

    printf("[REC] Recording thread started (audio frame: %zu samples, WebRTC frame: %d samples)\n",
           frame_samples, webrtc_frame_size);

    /* 分配缓冲区 */
    int16_t *mic_buffer = malloc(frame_bytes);
    int16_t *processed_buffer = malloc(frame_bytes);  /* 存储处理后的音频 */
    uint8_t *opus_buffer = malloc(frame_bytes);

    /* WebRTC 处理缓冲区 */
    int16_t *webrtc_in = malloc(webrtc_frame_size * audio_config.channels * sizeof(int16_t));
    int16_t *webrtc_out = malloc(webrtc_frame_size * audio_config.channels * sizeof(int16_t));

    while (g_app.running && g_app.state == STATE_LISTENING) {
        /* 读取音频数据 */
        int frames = audio_record_read(mic, mic_buffer, frame_samples);
        if (frames <= 0) {
            usleep(10000);  /* 10ms 延迟 */
            continue;
        }

        /* 如果音频帧大小与 WebRTC 帧大小不同，需要分块处理 */
        if (frames != webrtc_frame_size) {
            /* 分块处理 */
            int total_processed = 0;
            int chunks = frames / webrtc_frame_size;

            for (int i = 0; i < chunks; i++) {
                int16_t *chunk_in = mic_buffer + (i * webrtc_frame_size * audio_config.channels);
                int16_t *chunk_out = processed_buffer + (i * webrtc_frame_size * audio_config.channels);

                /* WebRTC 处理每一块 */
                int processed = webrtc_audio_process_mic(webrtc, chunk_in, webrtc_frame_size,
                                                          NULL, 0, chunk_out);
                if (processed < 0) {
                    fprintf(stderr, "[REC] WebRTC processing failed at chunk %d\n", i);
                    total_processed = -1;
                    break;
                }
                total_processed += processed;
            }

            if (total_processed <= 0) {
                continue;
            }

            /* Opus 编码整个帧 */
            int encoded = xz_opus_encode(opus, processed_buffer, total_processed,
                                         opus_buffer, frame_bytes);
            if (encoded < 0) {
                fprintf(stderr, "[REC] Opus encoding failed\n");
                continue;
            }

            /* 发送二进制数据 */
            if (ws_send_binary(ws, opus_buffer, encoded) != 0) {
                fprintf(stderr, "[REC] Failed to send audio data\n");
                break;
            }

        } else {
            /* 帧大小匹配，直接处理 */
            int processed = webrtc_audio_process_mic(webrtc, mic_buffer, frames,
                                                      NULL, 0, processed_buffer);
            if (processed < 0) {
                fprintf(stderr, "[REC] WebRTC processing failed\n");
                continue;
            }

            /* Opus 编码 */
            int encoded = xz_opus_encode(opus, processed_buffer, processed,
                                         opus_buffer, frame_bytes);
            if (encoded < 0) {
                fprintf(stderr, "[REC] Opus encoding failed\n");
                continue;
            }

            /* 发送二进制数据 */
            if (ws_send_binary(ws, opus_buffer, encoded) != 0) {
                fprintf(stderr, "[REC] Failed to send audio data\n");
                break;
            }
        }
    }

    free(mic_buffer);
    free(processed_buffer);
    free(opus_buffer);
    free(webrtc_in);
    free(webrtc_out);

    printf("[REC] Recording thread stopped\n");
    return NULL;
}

/* 发送 Listen 消息 */
static int send_listen_message(listen_state_t state, listen_mode_t mode) {
    websocket_connection_t *ws = (websocket_connection_t *)g_app.ws_conn;

    cJSON *json = cJSON_CreateObject();

    /* 添加 session_id */
    if (strlen(g_app.session_id) > 0) {
        cJSON_AddStringToObject(json, "session_id", g_app.session_id);
    }

    /* 添加 type */
    cJSON_AddStringToObject(json, "type", "listen");

    /* 添加 state */
    const char *state_str = (state == LISTEN_STATE_STARTING || state == LISTEN_STATE_STARTED) ? "start" : "stop";
    cJSON_AddStringToObject(json, "state", state_str);

    /* 添加 mode */
    const char *mode_str = NULL;
    if (mode == LISTEN_MODE_AUTO) {
        mode_str = "auto";
    } else if (mode == LISTEN_MODE_MANUAL) {
        mode_str = "manual";
    } else {
        mode_str = "realtime";
    }
    cJSON_AddStringToObject(json, "mode", mode_str);

    char *message = cJSON_PrintUnformatted(json);

    /* 打印发送的消息 */
    printf("[MSG] Sending: %s\n", message);

    int ret = ws_send_text(ws, message);
    free(message);
    cJSON_Delete(json);

    return ret;
}

/* 启动录音 */
static int start_listening(listen_mode_t mode) {
    if (g_app.is_listening) {
        return 0;
    }

    /* 发送 Listen start 消息 */
    if (send_listen_message(LISTEN_STATE_STARTED, mode) != 0) {
        return -1;
    }

    /* 启动录音 */
    audio_record_t *mic = (audio_record_t *)g_app.audio_record;
    if (audio_record_start(mic) != 0) {
        fprintf(stderr, "[MAIN] Failed to start recording\n");
        return -1;
    }

    /* 创建录音线程 */
    pthread_t rec_thread;
    if (pthread_create(&rec_thread, NULL, recording_thread, NULL) != 0) {
        fprintf(stderr, "[MAIN] Failed to create recording thread\n");
        audio_record_stop(mic);
        return -1;
    }
    pthread_detach(rec_thread);

    g_app.is_listening = true;
    set_state(STATE_LISTENING);

    return 0;
}

/* 停止录音 */
static int stop_listening(void) {
    if (!g_app.is_listening) {
        return 0;
    }

    /* 先改变状态，让录音线程能退出循环 */
    g_app.is_listening = false;
    set_state(STATE_CONNECTED);

    /* 发送 Listen stop 消息 */
    send_listen_message(LISTEN_STATE_STOPPED, LISTEN_MODE_AUTO);

    /* 停止录音 */
    audio_record_t *mic = (audio_record_t *)g_app.audio_record;
    audio_record_stop(mic);

    /* 等待录音线程退出 */
    usleep(50000);  /* 50ms 延迟 */

    return 0;
}

/* 根据服务器音频参数重新初始化播放设备和解码器 */
static int reinit_playback_for_server_params(int sample_rate, int channels, int frame_duration) {
    printf("[MAIN] Reinitializing playback for server audio params:\n");
    printf("       sample_rate=%d, channels=%d, frame_duration=%d\n",
           sample_rate, channels, frame_duration);

    /* 保存服务器音频参数 */
    g_app.server_sample_rate = sample_rate;
    g_app.server_channels = channels;
    g_app.server_frame_duration = frame_duration;

    /* 关闭旧的播放设备和解码器 */
    if (g_app.audio_play) {
        audio_play_close((audio_play_t *)g_app.audio_play);
        g_app.audio_play = NULL;
    }

    if (g_app.opus_decoder) {
        xz_opus_decoder_destroy((xz_opus_decoder_t *)g_app.opus_decoder);
        g_app.opus_decoder = NULL;
    }

    /* 创建新的播放设备配置 */
    audio_config_t play_config = {
        .sample_rate = sample_rate,
        .channels = channels,
        .bits_per_sample = 16,
        .frame_duration = frame_duration
    };

    /* 打开播放设备 */
    g_app.audio_play = audio_play_open(NULL, &play_config);
    if (!g_app.audio_play) {
        fprintf(stderr, "[MAIN] Failed to open playback device with server params\n");
        return -1;
    }

    /* 创建新的 Opus 解码器 */
    xz_opus_config_t opus_config;
    xz_opus_get_default_config(&opus_config, sample_rate, channels);
    opus_config.frame_size = xz_opus_get_frame_size(sample_rate, frame_duration);

    g_app.opus_decoder = xz_opus_decoder_create(&opus_config);
    if (!g_app.opus_decoder) {
        fprintf(stderr, "[MAIN] Failed to create Opus decoder with server params\n");
        return -1;
    }

    printf("[MAIN] Playback reinitialized successfully\n");
    return 0;
}

/* 处理 TTS 消息 */
static void handle_tts_message(cJSON *tts) {
    cJSON *state = cJSON_GetObjectItem(tts, "state");
    if (!state || !cJSON_IsString(state)) {
        return;
    }

    const char *state_str = state->valuestring;
    printf("[TTS] State: %s\n", state_str);

    if (strcmp(state_str, "start") == 0) {
        /* TTS 开始，停止录音 */
        if (g_app.is_listening) {
            stop_listening();
        }

        /* 启动播放 */
        audio_play_t *play = (audio_play_t *)g_app.audio_play;
        if (audio_play_start(play) != 0) {
            fprintf(stderr, "[TTS] Failed to start playback\n");
        }

        g_app.is_playing = true;
        set_state(STATE_SPEAKING);

    } else if (strcmp(state_str, "stop") == 0) {
        /* TTS 结束 */
        audio_play_t *play = (audio_play_t *)g_app.audio_play;
        audio_play_stop(play);

        g_app.is_playing = false;

        /* 自动交互模式 */
        if (g_app.config.auto_interaction) {
            printf("[AUTO] TTS stopped, auto-restart listening in 500ms...\n");
            usleep(500000);  /* 500ms 延迟 */
            set_state(STATE_CONNECTED);
            start_listening(LISTEN_MODE_AUTO);
        } else {
            set_state(STATE_CONNECTED);
        }
    }
}

/* 处理二进制音频数据 */
static void handle_binary_audio(const uint8_t *data, int len) {
    if (!g_app.is_playing) {
        return;
    }

    /* Opus 解码 */
    xz_opus_decoder_t *opus = (xz_opus_decoder_t *)g_app.opus_decoder;
    audio_play_t *play = (audio_play_t *)g_app.audio_play;

    const audio_config_t *config = audio_play_get_config(play);
    size_t frame_samples = audio_ms_to_frames(config, config->frame_duration);

    /* 使用静态缓冲区避免重复分配 */
    static int16_t pcm_buffer[2880];  /* 最大支持 48000 Hz * 60 ms = 2880 samples */

    /* 确保缓冲区足够大 */
    if (frame_samples > sizeof(pcm_buffer) / sizeof(int16_t)) {
        fprintf(stderr, "[AUDIO] Frame size too large: %zu\n", frame_samples);
        return;
    }

    int decoded = xz_opus_decode(opus, data, len, pcm_buffer, frame_samples, 0);
    if (decoded > 0) {
        /* 直接播放解码后的音频，不进行 WebRTC 处理
           WebRTC 只用于录音端处理，不应该用于播放端 */
        audio_play_write(play, pcm_buffer, decoded);
    }
}

/* 心跳检查 */
static void check_heartbeat(void) {
    uint64_t now = get_time_ms();
    if (now - g_app.last_heartbeat_time >= g_app.heartbeat_interval_ms) {
        websocket_connection_t *ws = (websocket_connection_t *)g_app.ws_conn;
        send_ping_message(ws);
        g_app.last_heartbeat_time = now;
        printf("[MAIN] Heartbeat sent\n");
    }
}

/* 主事件循环 */
static void main_loop(void) {
    websocket_connection_t *ws = (websocket_connection_t *)g_app.ws_conn;

    char buffer[8192];
    int opcode;

    while (g_app.running) {
        /* 检测键盘输入 */
        int ch = try_get_key();
        if (ch > 0) {
            handle_key_command(ch);
        }

        /* 心跳检查 */
        check_heartbeat();

        /* 检查是否有 WebSocket 数据可读 */
        if (ws_has_data(ws)) {
            int len = ws_recv_frame(ws, buffer, sizeof(buffer) - 1, &opcode);

            if (len < 0) {
                printf("[MAIN] Connection error\n");
                break;
            }

            if (len == 0) {
                continue;
            }

            /* 处理二进制消息 (音频数据) */
            if (opcode == WS_OPCODE_BINARY) {
                handle_binary_audio((uint8_t *)buffer, len);
                continue;
            }

            /* 处理文本消息 */
            if (opcode == WS_OPCODE_TEXT) {
                buffer[len] = '\0';

                /* 打印接收到的 JSON 内容 */
                printf("[MSG] Received: %s\n", buffer);

                cJSON *json = cJSON_Parse(buffer);
                if (!json) {
                    fprintf(stderr, "[MAIN] Failed to parse JSON\n");
                    continue;
                }

                cJSON *type = cJSON_GetObjectItem(json, "type");
                if (!type || !cJSON_IsString(type)) {
                    fprintf(stderr, "[MAIN] Message missing type field\n");
                    cJSON_Delete(json);
                    continue;
                }

                const char *type_str = type->valuestring;
                printf("[MAIN] Message type: %s\n", type_str);

                if (strcmp(type_str, "hello") == 0) {
                    printf("[MAIN] Hello handshake confirmed\n");
                    set_state(STATE_CONNECTED);

                    /* 解析音频参数 */
                    cJSON *audio_params = cJSON_GetObjectItem(json, "audio_params");
                    if (audio_params) {
                        cJSON *format = cJSON_GetObjectItem(audio_params, "format");
                        cJSON *sample_rate = cJSON_GetObjectItem(audio_params, "sample_rate");
                        cJSON *channels = cJSON_GetObjectItem(audio_params, "channels");
                        cJSON *frame_duration = cJSON_GetObjectItem(audio_params, "frame_duration");

                        if (sample_rate && channels && frame_duration) {
                            int sr = sample_rate->valueint;
                            int ch = channels->valueint;
                            int fd = frame_duration->valueint;

                            printf("[MAIN] Server audio params:\n");
                            printf("       format: %s\n", format ? format->valuestring : "unknown");
                            printf("       sample_rate: %d Hz\n", sr);
                            printf("       channels: %d\n", ch);
                            printf("       frame_duration: %d ms\n", fd);

                            /* 重新初始化播放设备和解码器 */
                            if (reinit_playback_for_server_params(sr, ch, fd) != 0) {
                                fprintf(stderr, "[MAIN] Failed to reinitialize playback\n");
                            }
                        }
                    }

                    /* 解析 session_id */
                    cJSON *session_id = cJSON_GetObjectItem(json, "session_id");
                    if (session_id && cJSON_IsString(session_id)) {
                        strncpy(g_app.session_id, session_id->valuestring, sizeof(g_app.session_id) - 1);
                        printf("[MAIN] Session ID: %s\n", g_app.session_id);
                    }

                    printf("[MAIN] Press 'F' to start listening\n");

                } else if (strcmp(type_str, "stt") == 0) {
                    cJSON *text = cJSON_GetObjectItem(json, "text");
                    if (text && cJSON_IsString(text)) {
                        printf("[STT] %s\n", text->valuestring);
                    }

                } else if (strcmp(type_str, "tts") == 0) {
                    /* TTS 消息是扁平结构，直接使用 json 对象 */
                    handle_tts_message(json);

                } else if (strcmp(type_str, "llm") == 0) {
                    cJSON *llm = cJSON_GetObjectItem(json, "llm");
                    if (llm) {
                        cJSON *emotion = cJSON_GetObjectItem(llm, "emotion");
                        cJSON *text = cJSON_GetObjectItem(llm, "text");
                        if (emotion && cJSON_IsString(emotion)) {
                            printf("[LLM] Emotion: %s\n", emotion->valuestring);
                        }
                        if (text && cJSON_IsString(text)) {
                            printf("[LLM] %s\n", text->valuestring);
                        }
                    }

                } else if (strcmp(type_str, "iot") == 0) {
                    printf("[IOT] IoT command received\n");

                } else {
                    printf("[MAIN] Unknown message type: %s\n", type_str);
                }

                cJSON_Delete(json);
            }
        }

        /* 没有数据时短暂休眠 */
        usleep(10000);  /* 10ms 延迟 */
    }

    /* 清理 */
    if (g_app.is_listening) {
        stop_listening();
    }
}

/* 初始化音频模块 */
static int init_audio_modules(void) {
    audio_config_t audio_config = {
        .sample_rate = g_app.config.sample_rate,
        .channels = g_app.config.channels,
        .bits_per_sample = 16,
        .frame_duration = g_app.config.frame_duration_ms
    };

    /* 打开录音设备 */
    g_app.audio_record = audio_record_open(NULL, &audio_config);
    if (!g_app.audio_record) {
        fprintf(stderr, "[MAIN] Failed to open recording device\n");
        return -1;
    }

    /* 打开播放设备 */
    g_app.audio_play = audio_play_open(NULL, &audio_config);
    if (!g_app.audio_play) {
        fprintf(stderr, "[MAIN] Failed to open playback device\n");
        return -1;
    }

    /* 创建 WebRTC 音频处理器 */
    webrtc_audio_config_t webrtc_config;
    webrtc_audio_get_default_config(&webrtc_config, audio_config.sample_rate, audio_config.channels);
    webrtc_config.vad_callback = vad_callback;
    webrtc_config.vad_user_data = NULL;

    g_app.webrtc_proc = webrtc_audio_processor_create(&webrtc_config);
    if (!g_app.webrtc_proc) {
        fprintf(stderr, "[MAIN] Failed to create WebRTC processor\n");
        return -1;
    }

    /* 创建 Opus 编码器 */
    xz_opus_config_t opus_config;
    xz_opus_get_default_config(&opus_config, audio_config.sample_rate, audio_config.channels);
    /* 计算正确的帧大小 */
    opus_config.frame_size = xz_opus_get_frame_size(audio_config.sample_rate, audio_config.frame_duration);
    opus_config.bitrate = 64000;

    g_app.opus_encoder = xz_opus_encoder_create(&opus_config);
    if (!g_app.opus_encoder) {
        fprintf(stderr, "[MAIN] Failed to create Opus encoder\n");
        return -1;
    }

    /* 创建 Opus 解码器 */
    g_app.opus_decoder = xz_opus_decoder_create(&opus_config);
    if (!g_app.opus_decoder) {
        fprintf(stderr, "[MAIN] Failed to create Opus decoder\n");
        return -1;
    }

    printf("[MAIN] Audio modules initialized\n");
    return 0;
}

/* 清理音频模块 */
static void cleanup_audio_modules(void) {
    if (g_app.audio_record) {
        audio_record_close((audio_record_t *)g_app.audio_record);
        g_app.audio_record = NULL;
    }

    if (g_app.audio_play) {
        audio_play_close((audio_play_t *)g_app.audio_play);
        g_app.audio_play = NULL;
    }

    if (g_app.webrtc_proc) {
        webrtc_audio_processor_destroy((webrtc_audio_processor_t *)g_app.webrtc_proc);
        g_app.webrtc_proc = NULL;
    }

    if (g_app.opus_encoder) {
        xz_opus_encoder_destroy((xz_opus_encoder_t *)g_app.opus_encoder);
        g_app.opus_encoder = NULL;
    }

    if (g_app.opus_decoder) {
        xz_opus_decoder_destroy((xz_opus_decoder_t *)g_app.opus_decoder);
        g_app.opus_decoder = NULL;
    }
}

/* 打印使用说明 */
static void print_usage(const char *prog_name) {
    printf("Usage: %s [OPTIONS]\n\n", prog_name);
    printf("Options:\n");
    printf("  -ota <url>          OTA activation server URL\n");
    printf("                      (default: https://api.tenclass.net/xiaozhi/ota/)\n");
    printf("  -ws <url>           WebSocket server URL\n");
    printf("                      (default: from activation response)\n");
    printf("  -token <string>     Authentication token (default: test-token)\n");
    printf("  -activate-only      Only perform activation, then exit\n");
    printf("  -no-auto            Disable auto-interaction mode\n");
    printf("  -silence-timeout    Auto-interaction timeout in seconds (default: 30)\n");
    printf("  -help, -h           Show this help\n");
    printf("\nExamples:\n");
    printf("  %s                              # Use defaults\n", prog_name);
    printf("  %s -activate-only               # Activate only\n", prog_name);
    printf("  %s -ws wss://server.com -token KEY\n", prog_name);
}

int main(int argc, char *argv[]) {
    /* 默认配置 */
    memset(&g_app, 0, sizeof(g_app));

    g_app.state = STATE_IDLE;
    g_app.running = true;

    strcpy(g_app.config.server_url, "wss://api.tenclass.net/xiaozhi/v1/");
    strcpy(g_app.config.token, "test-token");
    g_app.config.auto_interaction = true;
    g_app.config.auto_silence_timeout = 30;
    g_app.config.sample_rate = 16000;
    g_app.config.channels = 1;
    g_app.config.frame_duration_ms = 60;
    g_app.config.verbose = false;

    /* 服务器音频参数 (初始值与本地配置相同，hello 消息后会更新) */
    g_app.server_sample_rate = 16000;
    g_app.server_channels = 1;
    g_app.server_frame_duration = 60;

    g_app.last_heartbeat_time = get_time_ms();
    g_app.heartbeat_interval_ms = 30000;  /* 30 秒 */

    /* 解析命令行参数 */
    const char *ota_url = "https://api.tenclass.net/xiaozhi/ota/";
    const char *ws_url = NULL;
    const char *token = NULL;
    bool activate_only = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-ota") == 0 && i + 1 < argc) {
            ota_url = argv[++i];
        } else if (strcmp(argv[i], "-ws") == 0 && i + 1 < argc) {
            ws_url = argv[++i];
        } else if (strcmp(argv[i], "-token") == 0 && i + 1 < argc) {
            token = argv[++i];
        } else if (strcmp(argv[i], "-activate-only") == 0) {
            activate_only = true;
        } else if (strcmp(argv[i], "-no-auto") == 0) {
            g_app.config.auto_interaction = false;
        } else if (strcmp(argv[i], "-silence-timeout") == 0 && i + 1 < argc) {
            g_app.config.auto_silence_timeout = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    /* 设置信号处理 */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    /* 初始化 libcurl */
    curl_global_init(CURL_GLOBAL_DEFAULT);

    /* 初始化设备信息 */
    device_info_t device;
    if (device_init_info(&device) != 0) {
        fprintf(stderr, "[MAIN] Failed to initialize device info\n");
        curl_global_cleanup();
        return 1;
    }

    printf("[MAIN] Device Info:\n");
    printf("       MAC Address: %s\n", device.mac_address);
    printf("       Client ID: %s\n", device.client_id);
    printf("       Board: %s\n", device.board_type);
    printf("       Version: %s\n\n", device.app_version);

    /* OTA 激活 */
    printf("[MAIN] Activating device...\n");
    ota_activation_response_t activation;
    if (ota_send_activation_request(ota_url, token, &device, &activation) != 0) {
        fprintf(stderr, "[MAIN] Activation failed\n");
        curl_global_cleanup();
        return 1;
    }

    if (activate_only) {
        printf("[MAIN] Activation complete. Exiting...\n");
        curl_global_cleanup();
        return 0;
    }

    /* 如果没有指定 WebSocket URL，使用激活响应中的 URL */
    if (!ws_url) {
        if (strlen(activation.websocket.url) > 0) {
            ws_url = activation.websocket.url;
        } else {
            ws_url = g_app.config.server_url;
        }
    }

    /* 如果没有指定 token，使用激活响应中的 token */
    if (!token) {
        if (strlen(activation.websocket.token) > 0) {
            token = activation.websocket.token;
        } else {
            token = g_app.config.token;
        }
    }

    /* 保存激活响应 */
    g_app.activation = &activation;

    /* 初始化音频模块 */
    if (init_audio_modules() != 0) {
        fprintf(stderr, "[MAIN] Failed to initialize audio modules\n");
        curl_global_cleanup();
        return 1;
    }

    /* 连接 WebSocket */
    printf("[MAIN] Connecting to WebSocket: %s\n", ws_url);
    set_state(STATE_CONNECTING);

    websocket_connection_t *ws = malloc(sizeof(websocket_connection_t));
    memset(ws, 0, sizeof(websocket_connection_t));
    g_app.ws_conn = ws;

    if (ws_connect(ws, ws_url, token, device.mac_address, device.client_id) != 0) {
        fprintf(stderr, "[MAIN] WebSocket connection failed\n");
        cleanup_audio_modules();
        free(ws);
        curl_global_cleanup();
        return 1;
    }

    /* 发送 Hello 消息 */
    printf("[MAIN] Sending Hello message...\n");
    if (send_hello_message(ws) != 0) {
        fprintf(stderr, "[MAIN] Failed to send Hello message\n");
    } else {
        printf("[MAIN] Hello message sent\n");
    }

    /* 初始化键盘控制 */
    init_keyboard();
    print_key_help();

    /* 主事件循环 */
    printf("\n[MAIN] Starting main event loop (Ctrl+C to exit)...\n\n");
    main_loop();

    /* 清理 */
    printf("\n[MAIN] Cleaning up...\n");
    restore_keyboard();

    if (g_app.is_listening) {
        stop_listening();
    }

    printf("[MAIN] Closing connection...\n");
    ws_close(ws);
    cleanup_audio_modules();
    free(ws);
    curl_global_cleanup();

    printf("[MAIN] Done.\n");
    return 0;
}
