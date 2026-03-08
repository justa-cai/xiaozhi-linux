#ifndef XIAOZHI_TYPES_H
#define XIAOZHI_TYPES_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 应用状态 */
typedef enum {
    STATE_IDLE = 0,          /* 空闲状态 */
    STATE_CONNECTING,       /* 建立连接中 */
    STATE_CONNECTED,        /* 已连接，等待开始 */
    STATE_LISTENING,        /* 监听/录音状态 */
    STATE_SPEAKING,         /* 播放状态 */
} app_state_t;

/* Listen 模式 */
typedef enum {
    LISTEN_MODE_AUTO = 0,    /* 自动模式 (检测到语音后自动开始) */
    LISTEN_MODE_MANUAL,      /* 手动模式 */
    LISTEN_MODE_REALTIME,    /* 实时模式 (持续录音) */
} listen_mode_t;

/* Listen 状态 */
typedef enum {
    LISTEN_STATE_STOPPED = 0,
    LISTEN_STATE_STARTING,
    LISTEN_STATE_STARTED,
    LISTEN_STATE_STOPPING,
} listen_state_t;

/* 应用配置 */
typedef struct {
    /* 服务器配置 */
    char server_url[256];
    char token[128];

    /* 设备信息 */
    char device_id[64];
    char client_id[64];

    /* 功能开关 */
    bool auto_interaction;        /* 自动交互模式 */
    int auto_silence_timeout;     /* 超时时间(秒) */

    /* 音频配置 */
    int sample_rate;
    int channels;
    int frame_duration_ms;

    /* 调试选项 */
    bool verbose;
} app_config_t;

/* 全局应用状态 */
typedef struct {
    app_config_t config;
    app_state_t state;
    bool running;

    /* WebSocket 连接 */
    void *ws_conn;  /* websocket_connection_t* */

    /* OTA 激活响应 */
    void *activation;  /* ota_activation_response_t* */

    /* 音频处理 */
    void *webrtc_proc;     /* webrtc_audio_processor_t* */
    void *opus_encoder;     /* xz_opus_encoder_t* */
    void *opus_decoder;     /* xz_opus_decoder_t* */
    void *audio_record;     /* audio_record_t* */
    void *audio_play;       /* audio_play_t* */

    /* 当前会话信息 */
    bool is_listening;
    bool is_playing;
    char session_id[64];

    /* 服务器音频参数 */
    int server_sample_rate;
    int server_channels;
    int server_frame_duration;

    /* 心跳 */
    uint64_t last_heartbeat_time;
    uint64_t heartbeat_interval_ms;

} application_t;

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_TYPES_H */
