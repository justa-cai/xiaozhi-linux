# 小智语音助手 Linux 实现规范 - 技术文档 V1.1

## 项目概述

**项目名称**: 小智 (XiaoZhi) 语音助手客户端 - Linux 实现
**项目类型**: 智能语音助手 IoT 客户端
**目标平台**: Linux (嵌入式/桌面)
**主要用途**: 为 IoT 设备提供实时语音交互能力

---

## 技术架构

### 核心技术栈

| 层级 | 技术选型 | 说明 |
|------|----------|------|
| 应用层 | C/C++ | 核心业务逻辑 |
| WebSocket 协议 | 自实现 | 从头实现 WebSocket 协议 |
| TLS/SSL | Mbed TLS 3.x | 加密通信 |
| TCP/IP | lwIP | 轻量级 TCP/IP 协议栈 |
| 音频编解码 | libopus | Opus 编解码 |
| 音频 I/O | ALSA / PulseAudio | Linux 音频系统 |
| JSON 解析 | cJSON | 轻量级 JSON 库 |
| 定时器 | POSIX Timer | 心跳、超时检测 |

### 系统架构图

```
┌─────────────────────────────────────────────────────────────┐
│                        应用层                                │
├─────────────────────────────────────────────────────────────┤
│  状态机  │  消息处理  │  音频管理  │  设备管理  │  配置管理  │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                      协议层 (自实现)                         │
├─────────────────────────────────────────────────────────────┤
│   WebSocket 协议实现  │  消息编解码  │  帧处理  │  掩码计算  │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                      传输层                                  │
├─────────────────────────────────────────────────────────────┤
│       Mbed TLS (TLS 1.2+)        │        lwIP (TCP)         │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                      系统层                                  │
├─────────────────────────────────────────────────────────────┤
│      ALSA/PulseAudio (音频)    │     Linux Kernel (网络)     │
└─────────────────────────────────────────────────────────────┘
```

---

## 依赖库版本要求

### 核心依赖

| 库 | 版本 | 许可证 | 用途 |
|----|------|--------|------|
| Mbed TLS | 3.0.x+ | Apache-2.0 | TLS 加密 |
| libopus | 1.3.x+ | BSD | Opus 编解码 |
| ALSA lib | 1.2.x+ | LGPL-2.1+ | Linux 音频 I/O |
| cJSON | 1.7.x+ | MIT | JSON 解析 |
| LVGL | 9.2.x+ | MIT | GUI 框架 |

### 可选依赖

| 库 | 版本 | 许可证 | 用途 |
|----|------|--------|------|
| libdrm | 2.4.x+ | MIT | DRM/KMS 显示支持 |
| libgbm | - | MIT | GBM 缓冲管理 |
| libx11 | 1.7.x+ | MIT | X11 显示支持 |
| libpulse | 14.0+ | LGPL-2.1+ | PulseAudio 支持 |

### 编译工具链

```
- GCC: 7.0+ (支持 C11)
- CMake: 3.10+
- Make: 4.0+
- pkg-config: 0.29+
```

### 系统要求

**最低要求**:
- CPU: 双核 1GHz+
- RAM: 512MB
- 存储: 100MB

**推荐配置**:
- CPU: 四核 1.5GHz+
- RAM: 1GB+
- 存储: 500MB+
- 显示: 320x240 或更高分辨率

---

## 目录结构

```
xiaozhi-linux/
├── src/                          # 源代码目录
│   ├── core/                     # 核心业务逻辑
│   │   ├── application.c         # 主应用程序
│   │   ├── state_machine.c       # 状态机
│   │   ├── message_handler.c     # 消息处理
│   │   ├── message_dispatcher.c  # 消息分发
│   │   └── event_loop.c          # 事件循环
│   ├── protocol/                 # 协议层
│   │   ├── websocket.c           # WebSocket 协议实现
│   │   ├── websocket.h
│   │   ├── frame.c               # 帧处理
│   │   ├── handshake.c           # 握手处理
│   │   ├── mask.c                # 掩码计算
│   │   └── protocol_version.c    # 协议版本管理
│   ├── network/                  # 网络层
│   │   ├── tls_wrapper.c         # Mbed TLS 封装
│   │   ├── tcp_wrapper.c         # TCP 封装
│   │   ├── connection.c          # 连接管理
│   │   ├── network_manager.c     # 网络管理器
│   │   └── dns_resolver.c        # DNS 解析
│   ├── audio/                    # 音频模块
│   │   ├── audio_service.c       # 音频服务
│   │   ├── audio_manager.c       # 音频管理器
│   │   ├── audio_queue.c         # 音频队列
│   │   ├── alsa_io.c             # ALSA I/O
│   │   ├── opus_codec.c          # Opus 编解码
│   │   ├── sound_effects.c       # 音效管理
│   │   ├── audio_input_task.c    # 音频输入任务
│   │   ├── audio_output_task.c   # 音频输出任务
│   │   └── opus_codec_task.c     # Opus 编解码任务
│   ├── gui/                      # GUI 模块
│   │   ├── gui_manager.c         # GUI 管理器
│   │   ├── lvgl/                 # LVGL 驱动
│   │   │   ├── lvgl_fb.c         # Framebuffer 驱动
│   │   │   ├── lvgl_drm.c        # DRM 驱动
│   │   │   └── lvgl_x11.c        # X11 驱动
│   │   ├── ui_components.c       # UI 组件
│   │   ├── status_bar.c          # 状态栏
│   │   ├── chat_view.c           # 聊天视图
│   │   ├── notification.c        # 通知系统
│   │   ├── theme_manager.c       # 主题管理器
│   │   └── input_handler.c       # 输入处理
│   ├── device/                   # 设备管理
│   │   ├── device_info.c         # 设备信息
│   │   ├── activation.c          # 设备激活
│   │   └── mac_address.c         # MAC 地址获取
│   ├── config/                   # 配置管理
│   │   ├── config_manager.c      # 配置管理器
│   │   ├── config_file.c         # 配置文件操作
│   │   └── config_validator.c    # 配置验证
│   ├── assets/                   # 资源管理
│   │   ├── asset_manager.c       # 资源管理器
│   │   ├── asset_loader.c        # 资源加载器
│   │   └── asset_downloader.c    # 资源下载器
│   ├── mcp/                      # MCP 模块
│   │   ├── mcp_server.c          # MCP 服务器
│   │   ├── mcp_tools.c           # MCP 工具
│   │   └── mcp_handlers.c        # MCP 处理器
│   ├── utils/                    # 工具函数
│   │   ├── json_helper.c         # JSON 辅助函数
│   │   ├── logger.c              # 日志系统
│   │   ├── uuid.c                # UUID 生成
│   │   └── ring_buffer.c         # 环形缓冲区
│   ├── heartbeat/                # 心跳模块
│   │   └── heartbeat.c           # 心跳实现
│   ├── reconnect/                # 重连模块
│   │   └── reconnect.c           # 重连实现
│   └── main.c                    # 主程序入口
├── include/                      # 头文件目录
│   ├── core/                     # 核心头文件
│   ├── protocol/                 # 协议头文件
│   ├── network/                  # 网络头文件
│   ├── audio/                    # 音频头文件
│   ├── gui/                      # GUI 头文件
│   ├── device/                   # 设备头文件
│   ├── config/                   # 配置头文件
│   ├── assets/                   # 资源头文件
│   ├── mcp/                      # MCP 头文件
│   ├── utils/                    # 工具头文件
│   ├── heartbeat/                # 心跳头文件
│   └── reconnect/                # 重连头文件
├── third_party/                  # 第三方库
│   ├── mbedtls/                  # Mbed TLS 源码
│   ├── opus/                     # libopus 源码
│   ├── cjson/                    # cJSON 源码
│   └── lvgl/                     # LVGL 源码
├── assets/                       # 资源文件
│   ├── fonts/                    # 字体文件
│   ├── images/                   # 图像文件
│   ├── emojis/                   # 表情文件
│   ├── sounds/                   # 音效文件
│   └── themes/                   # 主题配置
├── tests/                        # 测试代码
├── docs/                         # 文档
├── scripts/                      # 构建脚本
├── config/                       # 配置文件
│   └── xiaozhi.conf              # 默认配置
├── CMakeLists.txt                # CMake 构建配置
├── README.md                     # 项目说明
└── LICENSE                       # 许可证
```

---

## WebSocket 协议实现

### 协议概述

WebSocket 是一种全双工通信协议，基于 TCP，在 HTTP 握手后升级为 WebSocket 连接。

### 握手流程

```
客户端                                        服务器
  │                                            │
  │ 1. HTTP Upgrade 请求                        │
  │ ──────────────────────────────────────────>│
  │ GET /xiaozhi/v1/ HTTP/1.1                  │
  │ Host: api.tenclass.net                     │
  │ Upgrade: websocket                         │
  │ Connection: Upgrade                        │
  │ Sec-WebSocket-Key: <dGhlIHNhbXBsZSBub25jZQ==>│
  │ Sec-WebSocket-Version: 13                  │
  │ Authorization: Bearer {token}               │
  │ Protocol-Version: 1                        │
  │ Device-Id: {mac_address}                    │
  │ Client-Id: {uuid}                           │
  │                                            │
  │ 2. HTTP Switching Protocols 响应            │
  │ <──────────────────────────────────────────│
  │ HTTP/1.1 101 Switching Protocols           │
  │ Upgrade: websocket                         │
  │ Connection: Upgrade                        │
  │ Sec-WebSocket-Accept: <s3pPLMBiTxaQ9kYGzzhRbK+xOo=>│
  │                                            │
  │ 3. WebSocket 连接建立，开始双向通信          │
  │═════════════════════════════════════════════│
```

### 数据帧格式

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-------+-+-------------+-------------------------------+
|F|R|R|R| opcode|M| Payload len |    Extended payload length    |
|I|S|S|S|  (4)  |A|     (7)     |             (16/63)           |
|N|V|V|V|       |S|             |   (if payload len==126/127)   |
| |1|2|3|       |K|             |                               |
+-+-+-+-+-------+-+-------------+ - - - - - - - - - - - - - - - +
|     Extended payload length continued, if payload len == 127  |
+ - - - - - - - - - - - - - - - +-------------------------------+
|                               |Masking-key, if MASK set to 1  |
+-------------------------------+-------------------------------+
| Masking-key (continued)       |          Payload Data         |
+-------------------------------- - - - - - - - - - - - - - - - +
|                     Payload Data continued ...                |
+---------------------------------------------------------------+
```

### 帧结构定义

```c
/* WebSocket 帧头结构 (2-14 bytes) */
typedef struct __attribute__((packed)) {
    unsigned int opcode: 4;      // 4 bits: 帧类型
    unsigned int rsv3: 1;        // 1 bit: 保留
    unsigned int rsv2: 1;        // 1 bit: 保留
    unsigned int rsv1: 1;        // 1 bit: 保留
    unsigned int fin: 1;         // 1 bit: 是否最后一帧

    unsigned int payload_len: 7; // 7 bits: 负载长度
    unsigned int mask: 1;        // 1 bit: 是否使用掩码
} ws_frame_header_t;

/* 操作码定义 */
#define WS_OPCODE_CONTINUATION  0x0
#define WS_OPCODE_TEXT         0x1
#define WS_OPCODE_BINARY        0x2
#define WS_OPCODE_CLOSE         0x8
#define WS_OPCODE_PING          0x9
#define WS_OPCODE_PONG          0xA

/* 帧状态 */
typedef enum {
    WS_STATE_CONNECTING     = 0,
    WS_STATE_OPEN           = 1,
    WS_STATE_CLOSING        = 2,
    WS_STATE_CLOSED         = 3
} ws_state_t;
```

### 握手实现

```c
/* 生成 Sec-WebSocket-Key */
int ws_generate_handshake_key(char *key_out, size_t key_len);

/* 计算 Sec-WebSocket-Acept */
int ws_compute_accept_key(const char *key, char *accept_out, size_t accept_len);

/* 构建 HTTP Upgrade 请求 */
int ws_build_handshake_request(
    const char *path,
    const char *host,
    const char *token,
    const char *device_id,
    const char *client_id,
    char *request_out,
    size_t request_len
);

/* 解析服务器响应 */
int ws_parse_handshake_response(
    const char *response,
    size_t response_len,
    char *accept_key_out,
    size_t accept_key_len
);
```

### 帧处理实现

```c
/* WebSocket 帧结构 */
typedef struct {
    ws_frame_header_t header;
    uint8_t mask_key[4];
    uint8_t *payload;
    size_t payload_len;
} ws_frame_t;

/* 创建帧 */
int ws_frame_create(ws_frame_t *frame, uint8_t opcode,
                   const uint8_t *data, size_t len, bool mask);

/* 释放帧 */
void ws_frame_free(ws_frame_t *frame);

/* 发送帧 */
int ws_send_frame(int fd, const ws_frame_t *frame);

/* 接收帧 */
int ws_recv_frame(int fd, ws_frame_t *frame);

/* 掩码/反掩码 */
void ws_mask_payload(uint8_t *data, size_t len, const uint8_t *mask);
```

### 消息类型处理

```c
/* 消息类型 */
typedef enum {
    MSG_TYPE_HELLO     = 0,
    MSG_TYPE_LISTEN    = 1,
    MSG_TYPE_ABORT     = 2,
    MSG_TYPE_IOT       = 3,
    MSG_TYPE_PING      = 4,
    MSG_TYPE_STT       = 10,   // 服务器 -> 客户端
    MSG_TYPE_TTS       = 11,   // 服务器 -> 客户端
    MSG_TYPE_LLM       = 12,   // 服务器 -> 客户端
} msg_type_t;

/* JSON 消息结构 */
typedef struct {
    msg_type_t type;
    char *data;
    size_t data_len;
} ws_message_t;

/* 解析 JSON 消息 */
int ws_parse_json_message(const char *json_str, ws_message_t *msg);

/* 构建 JSON 消息 */
int ws_build_json_message(const ws_message_t *msg, char *json_out, size_t json_len);
```

---

## lwIP TCP/IP 集成

### lwIP 初始化

```c
/* lwIP 网络配置 */
typedef struct {
    char ip_addr[16];      // IP 地址
    char netmask[16];      // 子网掩码
    char gateway[16];      // 网关地址
    char dns[16];          // DNS 服务器
} lwip_config_t;

/* 初始化 lwIP */
int lwip_init(const lwip_config_t *config);

/* DNS 查询 */
int lwip_dns_lookup(const char *hostname, char *ip_out, size_t ip_len);
```

### TCP 封装

```c
/* TCP 连接 */
typedef struct {
    struct tcp_pcb *pcb;
    bool connected;
    char rx_buffer[4096];
    size_t rx_len;
} tcp_connection_t;

/* 创建 TCP 连接 */
int tcp_connect(tcp_connection_t *conn, const char *host, uint16_t port);

/* 发送数据 */
int tcp_send(tcp_connection_t *conn, const uint8_t *data, size_t len);

/* 接收数据 */
int tcp_recv(tcp_connection_t *conn, uint8_t *data, size_t len);

/* 关闭连接 */
void tcp_close(tcp_connection_t *conn);
```

---

## Mbed TLS 集成

### TLS 初始化

```c
/* TLS 配置 */
typedef struct {
    bool verify_cert;         // 是否验证证书
    const char *ca_file;       // CA 证书文件
    const char *crt_file;      // 客户端证书文件
    const char *key_file;      // 客户端私钥文件
} tls_config_t;

/* TLS 连接 */
typedef struct {
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_net_context net_ctx;
    bool connected;
} tls_connection_t;

/* 初始化 TLS */
int tls_init(tls_connection_t *conn, const tls_config_t *config);

/* TLS 握手 */
int tls_handshake(tls_connection_t *conn, const char *host, uint16_t port);

/* 发送数据 */
int tls_send(tls_connection_t *conn, const uint8_t *data, size_t len);

/* 接收数据 */
int tls_recv(tls_connection_t *conn, uint8_t *data, size_t len);

/* 关闭连接 */
void tls_close(tls_connection_t *conn);
```

### WebSocket over TLS

```c
/* WebSocket TLS 连接 */
typedef struct {
    tls_connection_t tls;
    ws_state_t state;
    char rx_buffer[8192];
    size_t rx_len;
} wss_connection_t;

/* 初始化 WSS 连接 */
int wss_connect(
    wss_connection_t *conn,
    const char *url,
    const char *token,
    const char *device_id,
    const char *client_id
);

/* WSS 发送帧 */
int wss_send_frame(wss_connection_t *conn, const ws_frame_t *frame);

/* WSS 接收帧 */
int wss_recv_frame(wss_connection_t *conn, ws_frame_t *frame);

/* 关闭 WSS 连接 */
void wss_close(wss_connection_t *conn);
```

---

## 音频处理模块

### ALSA 音频 I/O

```c
/* ALSA 录音参数 */
typedef struct {
    const char *device_name;     // 设备名称，默认 "default"
    unsigned int sample_rate;    // 采样率 16000
    unsigned int channels;       // 声道数 1
    snd_pcm_format_t format;     // 格式 SND_PCM_FORMAT_S16_LE
    unsigned int frames;         // 帧大小 960 (60ms @ 16kHz)
} alsa_capture_params_t;

/* ALSA 播放参数 */
typedef struct {
    const char *device_name;     // 设备名称，默认 "default"
    unsigned int sample_rate;    // 采样率 16000
    unsigned int channels;       // 声道数 1
    snd_pcm_format_t format;     // 格式 SND_PCM_FORMAT_S16_LE
    unsigned int frames;         // 帧大小 960 (60ms @ 16kHz)
} alsa_playback_params_t;

/* ALSA 录音句柄 */
typedef struct {
    snd_pcm_t *handle;
    alsa_capture_params_t params;
    bool capturing;
} alsa_capture_t;

/* ALSA 播放句柄 */
typedef struct {
    snd_pcm_t *handle;
    alsa_playback_params_t params;
    bool playing;
    ring_buffer_t *buffer;       // 环形缓冲区
} alsa_playback_t;

/* 打开录音设备 */
int alsa_capture_open(alsa_capture_t *capture, const alsa_capture_params_t *params);

/* 开始录音 */
int alsa_capture_start(alsa_capture_t *capture);

/* 读取音频数据 */
int alsa_capture_read(alsa_capture_t *capture, int16_t *buffer, size_t frames);

/* 停止录音 */
int alsa_capture_stop(alsa_capture_t *capture);

/* 关闭录音设备 */
void alsa_capture_close(alsa_capture_t *capture);

/* 打开播放设备 */
int alsa_playback_open(alsa_playback_t *playback, const alsa_playback_params_t *params);

/* 开始播放 */
int alsa_playback_start(alsa_playback_t *playback);

/* 写入音频数据 */
int alsa_playback_write(alsa_playback_t *playback, const int16_t *buffer, size_t frames);

/* 停止播放 */
int alsa_playback_stop(alsa_playback_t *playback);

/* 关闭播放设备 */
void alsa_playback_close(alsa_playback_t *playback);
```

### Opus 编解码

```c
/* Opus 编码器 */
typedef struct {
    OpusEncoder *encoder;
    opus_int32 sample_rate;
    int channels;
    int application;
} opus_encoder_t;

/* Opus 解码器 */
typedef struct {
    OpusDecoder *decoder;
    opus_int32 sample_rate;
    int channels;
} opus_decoder_t;

/* 创建 Opus 编码器 */
int opus_encoder_create(
    opus_encoder_t *enc,
    opus_int32 sample_rate,
    int channels,
    int application
);

/* Opus 编码 */
int opus_encode(
    opus_encoder_t *enc,
    const int16_t *pcm,
    int frame_size,
    uint8_t *opus_data,
    opus_int32 *opus_len
);

/* 创建 Opus 解码器 */
int opus_decoder_create(
    opus_decoder_t *dec,
    opus_int32 sample_rate,
    int channels
);

/* Opus 解码 */
int opus_decode(
    opus_decoder_t *dec,
    const uint8_t *opus_data,
    opus_int32 opus_len,
    int16_t *pcm,
    int frame_size,
    int decode_fec
);
```

### 音频管理器

```c
/* 音频管理器 */
typedef struct {
    alsa_capture_t capture;
    alsa_playback_t playback;
    opus_encoder_t encoder;
    opus_decoder_t decoder;
    bool initialized;
    audio_callback_t callback;
    void *callback_user_data;
} audio_manager_t;

/* 初始化音频管理器 */
int audio_manager_init(audio_manager_t *mgr);

/* 启动音频管理器 */
int audio_manager_start(audio_manager_t *mgr);

/* 停止音频管理器 */
int audio_manager_stop(audio_manager_t *mgr);

/* 音频数据回调 */
typedef void (*audio_callback_t)(int16_t *data, size_t frames, void *user_data);
```

---

## 设备管理模块

### 设备信息获取

```c
/* 设备信息结构 */
typedef struct {
    char mac_address[18];       // MAC 地址 "aa:bb:cc:dd:ee:ff"
    char client_id[37];         // 客户端 UUID
    char board_type[32];        // 板型号
    char app_version[16];       // 应用版本
    char chip_model[32];        // 芯片型号
    uint32_t flash_size;        // Flash 大小
    uint32_t heap_size;         // 堆大小
} device_info_t;

/* 获取 MAC 地址 */
int device_get_mac_address(char *mac_out, size_t mac_len);

/* 生成 UUID */
int device_generate_uuid(char *uuid_out, size_t uuid_len);

/* 获取系统信息 */
int device_get_system_info(device_info_t *info);
```

### 设备激活

```c
/* HTTP 客户端 (用于 OTA) */
typedef struct {
    tls_connection_t tls;
    char rx_buffer[4096];
    size_t rx_len;
} http_client_t;

/* OTA 激活响应 */
typedef struct {
    char mqtt_endpoint[256];
    char mqtt_client_id[64];
    char mqtt_publish_topic[128];
    char mqtt_subscribe_topic[128];
    char activation_code[64];
    char firmware_version[32];
} ota_response_t;

/* 发送 OTA 激活请求 */
int ota_send_activation_request(
    http_client_t *http,
    const device_info_t *info,
    const char *server_url
);

/* 解析 OTA 响应 */
int ota_parse_response(const char *json_str, ota_response_t *response);

/* 检查激活状态 */
int device_check_activation(device_info_t *info);
```

---

## 状态机实现

### 状态定义

```c
/* 客户端状态 - 完整状态定义 */
typedef enum {
    STATE_UNKNOWN          = 0,    // 未知
    STATE_STARTING         = 1,    // 启动中
    STATE_WIFI_CONFIGURING = 2,    // WiFi配置 (Linux: 网络配置)
    STATE_IDLE             = 3,    // 空闲
    STATE_CONNECTING       = 4,    // 连接中
    STATE_LISTENING        = 5,    // 录音中
    STATE_SPEAKING         = 6,    // 播放中
    STATE_UPGRADING        = 7,    // 升级中
    STATE_ACTIVATING       = 8,    // 激活中
    STATE_AUDIO_TESTING    = 9,    // 音频测试
    STATE_FATAL_ERROR      = 10    // 致命错误
} client_state_t;

/* 状态机结构 */
typedef struct {
    client_state_t current_state;
    client_state_t previous_state;
    pthread_mutex_t state_lock;
    state_change_callback_t callback;
    void *callback_data;
    time_t state_enter_time;  // 状态进入时间
} state_machine_t;

/* 状态变更回调 */
typedef void (*state_change_callback_t)(
    client_state_t old_state,
    client_state_t new_state,
    void *user_data
);
```

### 状态转换图

```
┌─────────────────────────────────────────────────────────────┐
│                      设备状态机                               │
└─────────────────────────────────────────────────────────────┘

     STATE_UNKNOWN (未知)
              │
              ▼
     STATE_STARTING (启动中)
              │
              ├──► STATE_WIFI_CONFIGURING (网络配置)
              │         │
              │         ▼
              │    [网络连接成功]
              │         │
              ▼         │
     STATE_ACTIVATING (激活中)
              │
              ▼
     STATE_IDLE (空闲)
              │
              ├──► [检测到唤醒词/用户启动]
              │         │
              │         ▼
              │    STATE_CONNECTING (连接中)
              │         │
              │         ├──► [连接成功]
              │         │         │
              │         │         ├──► STATE_LISTENING (录音中)
              │         │         │         │
              │         │         │         ├──► [TTS开始]
              │         │         │         │         │
              │         │         │         │         ▼
              │         │         │         │  STATE_SPEAKING (播放中)
              │         │         │         │         │
              │         │         │         │         └──► [TTS结束]
              │         │         │         │                  │
              │         │         │         └──────────────────┘
              │         │         │
              │         │         └──► [用户停止/超时]
              │         │
              │         └──► [连接失败]
              │
              ├──► STATE_UPGRADING (升级中)
              │
              ├──► STATE_AUDIO_TESTING (音频测试)
              │
              └──► STATE_FATAL_ERROR (致命错误)
```

### 有效状态转换规则

```c
/* 状态转换表 */
typedef struct {
    client_state_t from_state;
    client_state_t to_state;
    bool allowed;
} state_transition_t;

/* 有效转换 */
static const state_transition_t valid_transitions[] = {
    {STATE_UNKNOWN, STATE_STARTING, true},
    {STATE_STARTING, STATE_WIFI_CONFIGURING, true},
    {STATE_STARTING, STATE_ACTIVATING, true},
    {STATE_WIFI_CONFIGURING, STATE_ACTIVATING, true},
    {STATE_WIFI_CONFIGURING, STATE_AUDIO_TESTING, true},
    {STATE_AUDIO_TESTING, STATE_WIFI_CONFIGURING, true},
    {STATE_ACTIVATING, STATE_UPGRADING, true},
    {STATE_ACTIVATING, STATE_IDLE, true},
    {STATE_ACTIVATING, STATE_WIFI_CONFIGURING, true},
    {STATE_UPGRADING, STATE_IDLE, true},
    {STATE_UPGRADING, STATE_ACTIVATING, true},
    {STATE_IDLE, STATE_CONNECTING, true},
    {STATE_IDLE, STATE_LISTENING, true},
    {STATE_IDLE, STATE_SPEAKING, true},
    {STATE_IDLE, STATE_ACTIVATING, true},
    {STATE_IDLE, STATE_UPGRADING, true},
    {STATE_IDLE, STATE_WIFI_CONFIGURING, true},
    {STATE_CONNECTING, STATE_IDLE, true},
    {STATE_CONNECTING, STATE_LISTENING, true},
    {STATE_LISTENING, STATE_SPEAKING, true},
    {STATE_LISTENING, STATE_IDLE, true},
    {STATE_SPEAKING, STATE_LISTENING, true},
    {STATE_SPEAKING, STATE_IDLE, true},
};
```

### 状态处理逻辑

**Idle 状态**:
```c
case STATE_IDLE:
    display->SetStatus("STANDBY");
    display->ClearChatMessages();
    display->SetEmotion("neutral");
    audio_service.EnableVoiceProcessing(false);
    audio_service.EnableWakeWordDetection(true);
    break;
```

**Listening 状态**:
```c
case STATE_LISTENING:
    display->SetStatus("LISTENING");
    display->SetEmotion("neutral");
    audio_service.EnableVoiceProcessing(true);
    audio_service.EnableWakeWordDetection(false);

    // 播放提示音
    if (play_popup_sound) {
        PlayPopupSound();
    }
    break;
```

**Speaking 状态**:
```c
case STATE_SPEAKING:
    display->SetStatus("SPEAKING");
    audio_service.EnableVoiceProcessing(false);
    audio_service.EnableWakeWordDetection(true);
    audio_service.ResetDecoder();
    break;
```

### 状态机操作

```c
/* 初始化状态机 */
int state_machine_init(state_machine_t *sm);

/* 设置状态 */
int state_machine_set_state(state_machine_t *sm, client_state_t new_state);

/* 获取状态 */
client_state_t state_machine_get_state(state_machine_t *sm);

/* 状态转换检查 */
bool state_machine_can_transition(
    state_machine_t *sm,
    client_state_t from_state,
    client_state_t to_state
);

/* 获取状态持续时间 */
time_t state_machine_get_state_duration(state_machine_t *sm);

/* 状态名称转换 */
const char* state_machine_state_to_string(client_state_t state);
```

---

## 消息处理模块

### 消息类型定义

```c
/* Hello 消息 */
typedef struct {
    int version;
    const char *transport;
    struct {
        const char *format;
        int sample_rate;
        int channels;
        int frame_duration;
    } audio_params;
} msg_hello_t;

/* Listen 消息 */
typedef struct {
    const char *session_id;
    const char *state;         // "start", "stop", "detect"
    const char *mode;          // "auto", "manual", "realtime"
    const char *text;          // 可选，当 state="detect" 时
} msg_listen_t;

/* STT 消息 (服务器 -> 客户端) */
typedef struct {
    const char *text;
} msg_stt_t;

/* TTS 消息 (服务器 -> 客户端) */
typedef struct {
    const char *state;         // "start", "stop", "sentence_start"
    const char *text;          // 可选
} msg_tts_t;

/* LLM 消息 (服务器 -> 客户端) */
typedef struct {
    const char *emotion;       // 表情名称
    const char *role;          // 角色
    const char *content;       // 内容
} msg_llm_t;

/* MCP 消息 (服务器 -> 客户端) */
typedef struct {
    const char *method;        // 方法名
    cJSON *params;            // 参数
} msg_mcp_t;

/* System 消息 (服务器 -> 客户端) */
typedef struct {
    const char *command;       // 命令: reboot, upgrade, etc
    cJSON *params;            // 参数
} msg_system_t;

/* Alert 消息 (服务器 -> 客户端) */
typedef struct {
    int status;               // 状态码
    const char *message;      // 消息
    const char *emotion;      // 表情
} msg_alert_t;

/* Ping 消息 */
typedef struct {
    uint64_t id;              // 时间戳
} msg_ping_t;
```

### 消息处理流程

```
WebSocket 接收 JSON
      │
      ▼
解析 "type" 字段
      │
      ├──► "hello" ─────────────────────────────────┐
      │     └─ 握手确认，初始化会话                 │
      │                                            │
      ├──► "tts" ─────────────────────────────────┐
      │     ├─ "state": "start" → 进入 Speaking 状态  │
      │     ├─ "state": "stop" → 回到 Listening/Idle │
      │     └─ "state": "sentence_start" → 显示助手消息
      │                                              │
      ├──► "stt" ─────────────────────────────────┐
      │     └─ "text": "..." → 显示用户消息        │
      │                                          │
      ├──► "llm" ─────────────────────────────────┐
      │     ├─ "emotion": "..." → 设置表情        │
      │     ├─ "role": "..." → 设置角色           │
      │     └─ "content": "..." → 显示内容        │
      │                                          │
      ├──► "mcp" ─────────────────────────────────┐
      │     └─ "method": "..." → MCP 工具调用     │
      │                                          │
      ├──► "system" ─────────────────────────────┐
      │     └─ "command": "reboot" → 重启设备    │
      │                                          │
      └──► "alert" ──────────────────────────────┐
            └─ status, message, emotion → 弹窗   │
```

### 消息处理函数

```c
/* 处理 Hello 消息 */
int handle_hello_message(const char *json_str);

/* 处理 STT 消息 */
int handle_stt_message(const char *json_str);

/* 处理 TTS 消息 */
int handle_tts_message(const char *json_str);

/* 处理 LLM 消息 */
int handle_llm_message(const char *json_str);

/* 处理 MCP 消息 */
int handle_mcp_message(const char *json_str);

/* 处理 System 消息 */
int handle_system_message(const char *json_str);

/* 处理 Alert 消息 */
int handle_alert_message(const char *json_str);

/* 处理 IoT 消息 */
int handle_iot_message(const char *json_str);

/* 处理 Pong 消息 */
int handle_pong_message(const char *json_str);

/* 消息分发器 */
int message_dispatch(const char *json_str);
```

### 消息处理实现

```c
/* 消息处理上下文 */
typedef struct {
    state_machine_t *state_machine;
    audio_manager_t *audio_manager;
    display_manager_t *display_manager;
    config_manager_t *config_manager;
} message_context_t;

/* 消息处理器注册表 */
typedef struct {
    const char *type;
    int (*handler)(const char *json_str, message_context_t *ctx);
} message_handler_t;

/* 消息处理器表 */
static const message_handler_t message_handlers[] = {
    {"hello", handle_hello_message},
    {"tts", handle_tts_message},
    {"stt", handle_stt_message},
    {"llm", handle_llm_message},
    {"mcp", handle_mcp_message},
    {"system", handle_system_message},
    {"alert", handle_alert_message},
    {"iot", handle_iot_message},
    {"pong", handle_pong_message},
    {NULL, NULL}
};

/* 消息分发实现 */
int message_dispatch(const char *json_str, message_context_t *ctx) {
    cJSON *json = cJSON_Parse(json_str);
    if (!json) {
        LOG_ERROR("Failed to parse JSON message");
        return -1;
    }

    cJSON *type_item = cJSON_GetObjectItem(json, "type");
    if (!type_item || !cJSON_IsString(type_item)) {
        LOG_ERROR("Missing or invalid 'type' field");
        cJSON_Delete(json);
        return -1;
    }

    const char *type = type_item->valuestring;

    // 查找并调用对应的处理器
    for (int i = 0; message_handlers[i].type != NULL; i++) {
        if (strcmp(type, message_handlers[i].type) == 0) {
            int ret = message_handlers[i].handler(json_str, ctx);
            cJSON_Delete(json);
            return ret;
        }
    }

    LOG_WARN("Unknown message type: %s", type);
    cJSON_Delete(json);
    return -1;
}
```

---

## GUI 系统设计

### GUI 框架选择

Linux 平台支持以下 GUI 框架:

| 框架 | 特点 | 适用场景 |
|------|------|----------|
| LVGL | 轻量级，嵌入式友好，与 ESP32 版本兼容 | 嵌入式 Linux，资源受限设备 |
| GTK+ | 成熟稳定，丰富的组件 | 桌面 Linux，传统应用 |
| Qt | 功能强大，跨平台，现代化 | 专业应用，复杂 UI |
| SDL2 | 简单高效，适合 2D 渲染 | 游戏，多媒体应用 |
| Framebuffer | 直接渲染，无依赖 | 极简系统，自定义 UI |

### 推荐方案: LVGL for Linux

**优势**:
- 与 ESP32 版本代码复用率高
- 轻量级，资源占用低
- 支持多种显示接口 (Linux Framebuffer, DRM, Wayland, X11)
- 丰富的 UI 组件和主题系统

### LVGL Linux 显示驱动

**Framebuffer 驱动**:
```c
/* LVGL Framebuffer 显示驱动 */
typedef struct {
    int fb_fd;                    // Framebuffer 设备文件描述符
    void *fb_mem;                 // 映射的显存
    size_t fb_size;               // 显存大小
    uint32_t width;               // 屏幕宽度
    uint32_t height;              // 屏幕高度
    uint32_t bpp;                 // 每像素位数
    lv_display_t *disp;           // LVGL 显示对象
} lvgl_fb_driver_t;

/* 初始化 Framebuffer 驱动 */
int lvgl_fb_init(lvgl_fb_driver_t *driver, const char *fb_dev);

/* Framebuffer 刷新回调 */
void lvgl_fb_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map);
```

**DRM/KMS 驱动** (现代 Linux):
```c
/* LVGL DRM 显示驱动 */
typedef struct {
    int drm_fd;                   // DRM 设备文件描述符
    uint32_t connector_id;        // 连接器 ID
    uint32_t crtc_id;             // CRTC ID
    drmModeModeInfo mode;         // 显示模式
    struct gbm_device *gbm_dev;   // GBM 设备
    struct gbm_surface *gbm_surf; // GBM 表面
    lv_display_t *disp;           // LVGL 显示对象
} lvgl_drm_driver_t;

/* 初始化 DRM 驱动 */
int lvgl_drm_init(lvgl_drm_driver_t *driver);

/* DRM 刷新回调 */
void lvgl_drm_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map);
```

### UI 布局设计

**主界面布局** (与 ESP32 版本一致):
```
┌─────────────────────────────────────────┐
│ top_bar_ (状态栏)                          │
│ [WiFi图标]      [静音] [电池图标]         │
├─────────────────────────────────────────┤
│ status_bar_ (透明状态文本覆盖层)           │
│ "正在连接..."                             │
├─────────────────────────────────────────┤
│ content_ (滚动聊天区域)                   │
│ ┌───────────────────────────────────┐   │
│ │ 助手消息 (左对齐，灰色气泡)       │   │
│ │ ┌─────────────────────────────┐   │   │
│ │ │ 你好！我是小智               │   │   │
│ │ └─────────────────────────────┘   │   │
│ └───────────────────────────────────┘   │
│ ┌───────────────────────────────────┐   │
│ │ 用户消息 (右对齐，绿色气泡)       │   │
│ │      ┌─────────────────────────┐   │   │
│ │      │ 今天天气怎么样？      │   │   │
│ │      └─────────────────────────┘   │   │
│ └───────────────────────────────────┘   │
└─────────────────────────────────────────┘
│ emoji_box_ / emoji_image_ (中央表情)     │
├─────────────────────────────────────────┤
│ bottom_bar_ (底部字幕)                    │
│ "今天天气怎么样？"                        │
└─────────────────────────────────────────┘
```

### 主题系统

**主题定义**:
```c
/* LVGL 主题配置 */
typedef struct {
    lv_color_t background_color;
    lv_color_t text_color;
    lv_color_t chat_background_color;
    lv_color_t user_bubble_color;       /* 绿色 #00FF00 */
    lv_color_t assistant_bubble_color;  /* 灰色 #DDDDDD */
    lv_color_t system_bubble_color;     /* 白色/透明 */
    lv_color_t low_battery_color;       /* 红色 #FF0000 */
} lvgl_theme_config_t;

/* 亮色主题 */
static const lvgl_theme_config_t theme_light = {
    .background_color = {.full = 0xFFFFFF},
    .text_color = {.full = 0x000000},
    .chat_background_color = {.full = 0xF5F5F5},
    .user_bubble_color = {.full = 0x00FF00},
    .assistant_bubble_color = {.full = 0xDDDDDD},
    .system_bubble_color = {.full = 0xFFFFFF},
    .low_battery_color = {.full = 0xFF0000}
};

/* 暗色主题 */
static const lvgl_theme_config_t theme_dark = {
    .background_color = {.full = 0x000000},
    .text_color = {.full = 0xFFFFFF},
    .chat_background_color = {.full = 0x1A1A1A},
    .user_bubble_color = {.full = 0x00FF00},
    .assistant_bubble_color = {.full = 0x222222},
    .system_bubble_color = {.full = 0x000000},
    .low_battery_color = {.full = 0xFF0000}
};
```

### 表情系统

**表情资源管理**:
```c
/* 表情类型 */
typedef enum {
    EMOTION_NEUTRAL,
    EMOTION_HAPPY,
    EMOTION_LAUGHING,
    EMOTION_FUNNY,
    EMOTION_SAD,
    EMOTION_ANGRY,
    EMOTION_CRYING,
    EMOTION_LOVING,
    EMOTION_EMBARRASSED,
    EMOTION_SURPRISED,
    EMOTION_SHOCKED,
    EMOTION_THINKING,
    EMOTION_WINKING,
    EMOTION_COOL,
    EMOTION_RELAXED,
    EMOTION_DELICIOUS,
    EMOTION_KISSY,
    EMOTION_CONFIDENT,
    EMOTION_SLEEPY,
    EMOTION_SILLY,
    EMOTION_CONFUSED
} emotion_type_t;

/* 设置表情 */
int display_set_emotion(emotion_type_t emotion);

/* 从文件加载表情 */
int display_load_emotion_from_file(emotion_type_t emotion, const char *file_path);
```

### 状态栏组件

**状态栏实现**:
```c
/* 状态栏组件 */
typedef struct {
    lv_obj_t *obj;
    lv_obj_t *wifi_icon;
    lv_obj_t *clock_label;
    lv_obj_t *mute_icon;
    lv_obj_t *battery_icon;
    lv_obj_t *battery_percent;
} status_bar_t;

/* 创建状态栏 */
status_bar_t* status_bar_create(lv_obj_t *parent);

/* 更新 WiFi 图标 */
void status_bar_update_wifi(status_bar_t *bar, bool connected, int signal_strength);

/* 更新时钟 */
void status_bar_update_clock(status_bar_t *bar);

/* 更新静音状态 */
void status_bar_update_mute(status_bar_t *bar, bool muted);

/* 更新电池状态 */
void status_bar_update_battery(status_bar_t *bar, int percent, bool charging);
```

### 通知系统

**通知实现**:
```c
/* 通知类型 */
typedef enum {
    NOTIFICATION_INFO,
    NOTIFICATION_WARNING,
    NOTIFICATION_ERROR,
    NOTIFICATION_SUCCESS
} notification_type_t;

/* 显示通知 */
void display_show_notification(const char *message, int duration_ms, notification_type_t type);

/* 隐藏通知 */
void display_hide_notification(void);
```

### 输入处理

**Linux 输入设备处理**:
```c
/* 输入设备类型 */
typedef enum {
    INPUT_TYPE_KEYBOARD,
    INPUT_TYPE_MOUSE,
    INPUT_TYPE_TOUCHSCREEN,
    INPUT_TYPE_GAMEPAD
} input_type_t;

/* 输入设备 */
typedef struct {
    int fd;                    // 设备文件描述符
    input_type_t type;
    char name[256];
    lv_indev_t *lv_indev;      // LVGL 输入设备
} input_device_t;

/* 初始化输入设备 */
int input_init(input_device_t *dev, const char *device_path, input_type_t type);

/* 输入线程 */
void* input_thread(void *arg);
```

### GUI 管理器

**GUI 管理器结构**:
```c
/* GUI 管理器 */
typedef struct {
    /* LVGL 相关 */
    lv_display_t *disp;
    lv_indev_t *indev;
    lv_group_t *group;

    /* 组件 */
    status_bar_t *status_bar;
    lv_obj_t *content;
    lv_obj_t *emoji_box;
    lv_obj_t *bottom_bar;

    /* 主题 */
    lvgl_theme_config_t current_theme;

    /* 线程 */
    pthread_t lvgl_thread;
    bool running;

    /* 同步 */
    pthread_mutex_t mutex;
} gui_manager_t;

/* 初始化 GUI 管理器 */
int gui_manager_init(gui_manager_t *mgr);

/* 启动 GUI 管理器 */
int gui_manager_start(gui_manager_t *mgr);

/* LVGL 任务 */
void* lvgl_task(void *arg);
```

---

## 资源管理系统

### 资源类型

```c
/* 资源类型 */
typedef enum {
    ASSET_TYPE_FONT,            /* 字体文件 */
    ASSET_TYPE_IMAGE,           /* 图像文件 */
    ASSET_TYPE_EMOJI,           /* 表情文件 */
    ASSET_TYPE_SOUND,           /* 音效文件 */
    ASSET_TYPE_MODEL,           /* 模型文件 */
    ASSET_TYPE_THEME,           /* 主题配置 */
    ASSET_TYPE_LANGUAGE         /* 语言包 */
} asset_type_t;
```

### 资源管理器

```c
/* 资源条目 */
typedef struct {
    char name[64];
    asset_type_t type;
    char path[256];
    uint32_t size;
    uint32_t checksum;
    time_t update_time;
} asset_entry_t;

/* 资源管理器 */
typedef struct {
    asset_entry_t *entries;
    int entry_count;
    char base_path[256];
    pthread_mutex_t mutex;
} asset_manager_t;

/* 初始化资源管理器 */
int asset_manager_init(asset_manager_t *mgr, const char *base_path);

/* 加载资源索引 */
int asset_manager_load_index(asset_manager_t *mgr, const char *index_file);

/* 查找资源 */
asset_entry_t* asset_manager_find(asset_manager_t *mgr, const char *name, asset_type_t type);

/* 获取资源路径 */
const char* asset_manager_get_path(asset_manager_t *mgr, const char *name, asset_type_t type);

/* 下载资源 */
int asset_manager_download(asset_manager_t *mgr, const char *url, const char *name, asset_type_t);

/* 更新资源 */
int asset_manager_update(asset_manager_t *mgr);
```

### 资源索引文件

**index.json 格式**:
```json
{
  "version": 1,
  "text_font": "fonts.bin",
  "emoji_collection": [
    {"name": "default", "file": "emoji.bin"}
  ],
  "skin": {
    "light": {
      "text_color": "#000000",
      "background_color": "#FFFFFF",
      "background_image": "bg_light.bin"
    },
    "dark": {
      "text_color": "#FFFFFF",
      "background_color": "#000000",
      "background_image": "bg_dark.bin"
    }
  },
  "sounds": {
    "startup": "startup.ogg",
    "wake_word": "wake_word.ogg",
    "notification": "notification.ogg"
  }
}
```

### 资源存储

**Linux 文件系统布局**:
```
/opt/xiaozhi/
├── assets/
│   ├── fonts/              # 字体文件
│   ├── images/             # 图像文件
│   ├── emojis/             # 表情文件
│   ├── sounds/             # 音效文件
│   ├── themes/             # 主题配置
│   └── languages/          # 语言包
├── config/
│   └── xiaozhi.conf        # 配置文件
└── cache/
    └── downloads/          # 临时下载
```

---

## MCP 协议实现

### MCP 服务器架构

```c
/* MCP 工具定义 */
typedef struct {
    const char *name;
    const char *description;
    bool is_user_tool;        /* 是否用户专用工具 */
    int (*handler)(const cJSON *params, cJSON *result);
} mcp_tool_t;

/* MCP 服务器 */
typedef struct {
    mcp_tool_t *tools;
    int tool_count;
    message_context_t *msg_ctx;
    pthread_mutex_t mutex;
} mcp_server_t;
```

### 内置 MCP 工具

**通用工具** (所有用户可用):
```c
/* 获取设备状态 */
int mcp_get_device_status(const cJSON *params, cJSON *result);

/* 设置音量 */
int mcp_audio_speaker_set_volume(const cJSON *params, cJSON *result);

/* 设置亮度 */
int mcp_screen_set_brightness(const cJSON *params, cJSON *result);

/* 设置主题 */
int mcp_screen_set_theme(const cJSON *params, cJSON *result);

/* 拍照分析 (需要摄像头支持) */
int mcp_camera_take_photo(const cJSON *params, cJSON *result);
```

**用户工具** (标注 "user" 仅用户可见):
```c
/* 获取系统信息 */
int mcp_get_system_info(const cJSON *params, cJSON *result);

/* 重启设备 */
int mcp_reboot(const cJSON *params, cJSON *result);

/* 升级固件 */
int mcp_upgrade_firmware(const cJSON *params, cJSON *result);

/* 获取屏幕信息 */
int mcp_screen_get_info(const cJSON *params, cJSON *result);

/* 截图上传 */
int mcp_screen_snapshot(const cJSON *params, cJSON *result);

/* 显示图片 */
int mcp_screen_preview_image(const cJSON *params, cJSON *result);

/* 设置资源下载 URL */
int mcp_assets_set_download_url(const cJSON *params, cJSON *result);
```

### MCP 消息处理

```c
/* MCP 消息类型 */
typedef enum {
    MCP_TOOLS_LIST,           /* 工具列表 */
    MCP_TOOLS_CALL,           /* 工具调用 */
    MCP_RESULT,               /* 结果返回 */
    MCP_ERROR                 /* 错误返回 */
} mcp_message_type_t;

/* 处理 MCP 消息 */
int mcp_handle_message(mcp_server_t *server, const char *json_str, char *response, size_t response_len);

/* 生成工具列表 */
int mcp_generate_tools_list(mcp_server_t *server, cJSON *tools_array);

/* 调用工具 */
int mcp_call_tool(mcp_server_t *server, const char *tool_name, const cJSON *params, cJSON *result);
```

### MCP 消息格式

**tools/list 请求**:
```json
{
  "type": "mcp",
  "method": "tools/list"
}
```

**tools/list 响应**:
```json
{
  "type": "mcp",
  "method": "tools/list",
  "result": {
    "tools": [
      {
        "name": "self.get_device_status",
        "description": "查询设备状态"
      },
      {
        "name": "self.audio_speaker.set_volume",
        "description": "控制音量",
        "parameters": {
          "type": "object",
          "properties": {
            "volume": {
              "type": "integer",
              "minimum": 0,
              "maximum": 100
            }
          }
        }
      }
    ]
  }
}
```

**tools/call 请求**:
```json
{
  "type": "mcp",
  "method": "tools/call",
  "params": {
    "name": "self.audio_speaker.set_volume",
    "arguments": {
      "volume": 80
    }
  }
}
```

**tools/call 响应**:
```json
{
  "type": "mcp",
  "method": "tools/call",
  "result": {
    "success": true,
    "data": {
      "volume": 80
    }
  }
}
```

---

## 音频服务详细架构

### 音频服务任务架构

```c
/* 音频服务 */
typedef struct {
    /* 任务 */
    pthread_t input_task;
    pthread_t output_task;
    pthread_t codec_task;

    /* 队列 */
    audio_queue_t encode_queue;
    audio_queue_t send_queue;
    audio_queue_t decode_queue;
    audio_queue_t playback_queue;

    /* 编解码器 */
    opus_encoder_t encoder;
    opus_decoder_t decoder;

    /* ALSA 设备 */
    alsa_capture_t capture;
    alsa_playback_t playback;

    /* 状态 */
    bool voice_processing_enabled;
    bool wake_word_detection_enabled;
    bool running;

    /* 同步 */
    pthread_mutex_t mutex;
    pthread_cond_t cond;
} audio_service_t;
```

### 音频处理流程

```
┌─────────────────────────────────────────────────────────┐
│                    AudioService                          │
├─────────────────────────────────────────────────────────┤
│                                                          │
│  AudioInputTask (优先级高，CPU 绑定)                      │
│  ├─ 读取 10ms 音频块                                    │
│  ├─ 唤醒词检测                                         │
│  ├─ 音频处理 (AEC/NS/VAD)                              │
│  └─ 输出处理队列                                       │
│                                                          │
│  AudioOutputTask (中等优先级)                             │
│  └─ 从播放队列输出 PCM 到 ALSA                          │
│                                                          │
│  OpusCodecTask (低优先级)                                 │
│  ├─ 编码: PCM → Opus (发送队列)                          │
│  ├─ 解码: Opus → PCM (播放队列)                          │
│  └─ 采样率转换                                         │
│                                                          │
└─────────────────────────────────────────────────────────┘
```

### 音频队列管理

```c
/* 音频队列 */
typedef struct {
    audio_frame_t *frames;
    int capacity;
    int count;
    int read_pos;
    int write_pos;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
} audio_queue_t;

/* 音频帧 */
typedef struct {
    int16_t *data;
    size_t frames;
    size_t size;
    bool is_opus;
} audio_frame_t;

/* 队列操作 */
int audio_queue_init(audio_queue_t *queue, int capacity);

int audio_queue_push(audio_queue_t *queue, const audio_frame_t *frame, uint32_t timeout_ms);

int audio_queue_pop(audio_queue_t *queue, audio_frame_t *frame, uint32_t timeout_ms);

void audio_queue_destroy(audio_queue_t *queue);
```

### 音频回调机制

```c
/* 音频回调类型 */
typedef enum {
    AUDIO_CALLBACK_SEND_QUEUE_AVAILABLE,  /* 发送队列可用 */
    AUDIO_CALLBACK_WAKE_WORD_DETECTED,    /* 检测到唤醒词 */
    AUDIO_CALLBACK_VAD_CHANGE,            /* VAD 状态变化 */
    AUDIO_CALLBACK_DECODE_COMPLETE,       /* 解码完成 */
} audio_callback_type_t;

/* 音频回调函数 */
typedef void (*audio_callback_fn)(audio_callback_type_t type, void *data, void *user_data);

/* 注册回调 */
int audio_service_register_callback(audio_service_t *service, audio_callback_fn callback, void *user_data);
```

---

## 心跳与重连

### 心跳实现

```c
/* 心跳配置 */
typedef struct {
    uint32_t interval_sec;    /* 心跳间隔（秒） */
    uint32_t timeout_sec;     /* 心跳超时（秒） */
} heartbeat_config_t;

/* 心跳结构 */
typedef struct {
    pthread_t thread;
    bool running;
    heartbeat_config_t config;
    wss_connection_t *conn;
    time_t last_send_time;
    time_t last_recv_time;
    uint64_t ping_id;
    pthread_mutex_t mutex;
} heartbeat_t;

/* 启动心跳 */
int heartbeat_start(heartbeat_t *hb, wss_connection_t *conn);

/* 停止心跳 */
int heartbeat_stop(heartbeat_t *hb);

/* 发送 Ping */
int heartbeat_send_ping(heartbeat_t *hb);

/* 心跳线程 */
void* heartbeat_thread(void *arg);

/* 检查超时 */
bool heartbeat_check_timeout(heartbeat_t *hb);
```

**心跳线程实现**:
```c
void* heartbeat_thread(void *arg) {
    heartbeat_t *hb = (heartbeat_t *)arg;

    while (hb->running) {
        time_t now = time(NULL);

        pthread_mutex_lock(&hb->mutex);

        /* 发送 Ping */
        if (now - hb->last_send_time >= hb->config.interval_sec) {
            heartbeat_send_ping(hb);
            hb->last_send_time = now;
        }

        /* 检查超时 */
        if (now - hb->last_recv_time >= hb->config.timeout_sec) {
            LOG_WARN("Heartbeat timeout, triggering reconnect");
            pthread_mutex_unlock(&hb->mutex);
            /* 触发重连 */
            break;
        }

        pthread_mutex_unlock(&hb->mutex);

        usleep(100000); /* 100ms */
    }

    return NULL;
}
```

### 自动重连

```c
/* 重连配置 */
typedef struct {
    uint32_t delay_ms;         /* 重连延迟（毫秒） */
    uint32_t max_retry;        /* 最大重试次数 */
    uint32_t backoff_ms;       /* 退避时间（毫秒） */
    bool exponential_backoff;  /* 指数退避 */
} reconnect_config_t;

/* 重连结构 */
typedef struct {
    pthread_t thread;
    bool running;
    reconnect_config_t config;
    wss_connection_t *conn;
    uint32_t retry_count;
    pthread_mutex_t mutex;
    reconnect_callback_t callback;
    void *callback_data;
} reconnect_t;

/* 重连回调 */
typedef void (*reconnect_callback_t)(bool success, void *data);

/* 启动重连 */
int reconnect_start(reconnect_t *rc, wss_connection_t *conn);

/* 停止重连 */
int reconnect_stop(reconnect_t *rc);

/* 重连线程 */
void* reconnect_thread(void *arg);

/* 计算退避时间 */
uint32_t reconnect_calculate_backoff(reconnect_t *rc);
```

**重连线程实现**:
```c
void* reconnect_thread(void *arg) {
    reconnect_t *rc = (reconnect_t *)arg;

    while (rc->running) {
        pthread_mutex_lock(&rc->mutex);

        /* 检查重试次数 */
        if (rc->config.max_retry > 0 && rc->retry_count >= rc->config.max_retry) {
            LOG_ERROR("Max retry attempts reached");
            pthread_mutex_unlock(&rc->mutex);
            break;
        }

        /* 计算退避时间 */
        uint32_t delay = reconnect_calculate_backoff(rc);
        LOG_INFO("Reconnecting in %u ms (attempt %u)", delay, rc->retry_count + 1);
        pthread_mutex_unlock(&rc->mutex);

        /* 等待 */
        usleep(delay * 1000);

        /* 尝试重连 */
        pthread_mutex_lock(&rc->mutex);
        rc->retry_count++;
        pthread_mutex_unlock(&rc->mutex);

        int ret = wss_reconnect(rc->conn);

        /* 通知回调 */
        if (rc->callback) {
            rc->callback(ret == 0, rc->callback_data);
        }

        if (ret == 0) {
            /* 重连成功 */
            LOG_INFO("Reconnected successfully");
            pthread_mutex_lock(&rc->mutex);
            rc->retry_count = 0;
            pthread_mutex_unlock(&rc->mutex);
            break;
        }
    }

    return NULL;
}
```

**指数退避计算**:
```c
uint32_t reconnect_calculate_backoff(reconnect_t *rc) {
    if (rc->config.exponential_backoff) {
        /* 指数退避: delay * 2^retry_count */
        uint32_t backoff = rc->config.backoff_ms * (1 << rc->retry_count);
        /* 最大不超过 60 秒 */
        return backoff > 60000 ? 60000 : backoff;
    } else {
        /* 固定延迟 */
        return rc->config.delay_ms;
    }
}
```

---

## 配置管理系统

### 配置命名空间

```c
/* 配置命名空间 */
typedef enum {
    CONFIG_NAMESPACE_MQTT,      // MQTT 配置
    CONFIG_NAMESPACE_WEBSOCKET, // WebSocket 配置
    CONFIG_NAMESPACE_OTA,       // OTA 配置
    CONFIG_NAMESPACE_ASSETS,    // 资源配置
    CONFIG_NAMESPACE_NETWORK,   // 网络配置 (Linux 替代 WiFi)
    CONFIG_NAMESPACE_AUDIO,     // 音频配置
    CONFIG_NAMESPACE_DISPLAY,   // 显示配置
    CONFIG_NAMESPACE_MCP,       // MCP 配置
} config_namespace_t;
```

### 配置结构定义

```c
/* WebSocket 配置 */
typedef struct {
    char url[256];
    char token[128];
    int protocol_version;
    char device_id[64];
    char client_id[64];
} websocket_config_t;

/* 网络配置 (Linux) */
typedef struct {
    char interface[32];         // 网络接口，如 eth0, wlan0
    bool use_dhcp;
    char static_ip[46];
    char netmask[46];
    char gateway[46];
    char dns[46];
} network_config_t;

/* 音频配置 */
typedef struct {
    int volume;                 /* 0-100 */
    bool mute;
    int wakeup_mode;            /* 0: AFE, 1: ESP */
    int power_level;            /* LOW_POWER, BALANCED, PERFORMANCE */
    char input_device[64];      /* ALSA 输入设备 */
    char output_device[64];     /* ALSA 输出设备 */
    int sample_rate;
    int channels;
} audio_config_t;

/* 显示配置 */
typedef struct {
    char driver[32];            /* fb, drm, x11, wayland */
    char device[64];            /* 设备路径 */
    int brightness;             /* 0-100 */
    char theme[32];             /* light, dark */
    bool auto_off;
    int auto_off_delay;
    int rotation;               /* 0, 90, 180, 270 */
} display_config_t;

/* OTA 配置 */
typedef struct {
    char server_url[256];
    char version_check_url[256];
    bool auto_check;
    int check_interval;         /* 小时 */
} ota_config_t;

/* 资源配置 */
typedef struct {
    char assets_url[256];
    char local_path[256];
    bool auto_update;
} assets_config_t;

/* MCP 配置 */
typedef struct {
    bool enabled;
    char server_url[256];
    int timeout_ms;
} mcp_config_t;
```

### 配置管理器

```c
/* 配置管理器 */
typedef struct {
    /* 配置数据 */
    websocket_config_t websocket;
    network_config_t network;
    audio_config_t audio;
    display_config_t display;
    ota_config_t ota;
    assets_config_t assets;
    mcp_config_t mcp;

    /* 持久化 */
    char config_file[256];
    bool dirty;

    /* 同步 */
    pthread_mutex_t mutex;
} config_manager_t;

/* 初始化配置管理器 */
int config_manager_init(config_manager_t *mgr, const char *config_file);

/* 加载配置 */
int config_manager_load(config_manager_t *mgr);

/* 保存配置 */
int config_manager_save(config_manager_t *mgr);

/* 获取配置 */
int config_manager_get(config_manager_t *mgr, config_namespace_t ns, void *config);

/* 设置配置 */
int config_manager_set(config_manager_t *mgr, config_namespace_t ns, const void *config);

/* 重置为默认值 */
int config_manager_reset(config_manager_t *mgr, config_namespace_t ns);
```

### 配置文件格式

**JSON 格式** (`xiaozhi.conf`):
```json
{
  "websocket": {
    "url": "wss://api.tenclass.net/xiaozhi/v1/",
    "token": "your-token-here",
    "protocol_version": 3,
    "device_id": "auto",
    "client_id": "auto"
  },
  "network": {
    "interface": "eth0",
    "use_dhcp": true
  },
  "audio": {
    "volume": 80,
    "mute": false,
    "input_device": "default",
    "output_device": "default",
    "sample_rate": 16000,
    "channels": 1
  },
  "display": {
    "driver": "fb",
    "device": "/dev/fb0",
    "brightness": 80,
    "theme": "light",
    "rotation": 0
  },
  "ota": {
    "server_url": "https://api.tenclass.net/ota/",
    "auto_check": true,
    "check_interval": 24
  },
  "mcp": {
    "enabled": true,
    "timeout_ms": 5000
  }
}
```

### 配置验证

```c
/* 配置验证函数 */
typedef int (*config_validator_t)(const void *config);

/* WebSocket 配置验证 */
int validate_websocket_config(const websocket_config_t *config);

/* 网络配置验证 */
int validate_network_config(const network_config_t *config);

/* 音频配置验证 */
int validate_audio_config(const audio_config_t *config);

/* 显示配置验证 */
int validate_display_config(const display_config_t *config);
```

---

## 完整 WebSocket 协议规范

### 协议版本

| 版本 | 特性 | 说明 |
|------|------|------|
| 1 | 原始 Opus | 纯 Opus 音频数据 |
| 2 | 带时间戳 | 包含时间戳信息 |
| 3 | 紧凑格式 | 优化的二进制格式 (推荐) |

### 握手请求头

```http
GET /xiaozhi/v1/ HTTP/1.1\r\n
Host: api.tenclass.net\r\n
Upgrade: websocket\r\n
Connection: Upgrade\r\n
Sec-WebSocket-Key: {base64_key}\r\n
Sec-WebSocket-Version: 13\r\n
Authorization: Bearer {token}\r\n
Protocol-Version: 3\r\n
Device-Id: {mac_address}\r\n
Client-Id: {uuid}\r\n
\r\n
```

### 握手响应头

```http
HTTP/1.1 101 Switching Protocols\r\n
Upgrade: websocket\r\n
Connection: Upgrade\r\n
Sec-WebSocket-Accept: {accept_key}\r\n
\r\n
```

### 消息格式定义

#### Hello 消息 (C -> S)

```json
{
  "type": "hello",
  "version": 1,
  "transport": "websocket",
  "audio_params": {
    "format": "opus",
    "sample_rate": 16000,
    "channels": 1,
    "frame_duration": 60
  }
}
```

#### Listen 消息 (C -> S)

```json
{
  "type": "listen",
  "session_id": "uuid-string",
  "state": "start",
  "mode": "auto",
  "text": "optional text when state=detect"
}
```

**state 字段说明**:
- `start`: 开始录音
- `stop`: 停止录音
- `detect`: 检测语音结束

**mode 字段说明**:
- `auto`: 服务器自动检测语音结束
- `manual`: 用户手动停止录音
- `realtime`: 实时全双工模式

#### Abort 消息 (C -> S)

```json
{
  "type": "abort",
  "session_id": "uuid-string",
  "reason": "user_cancelled"
}
```

#### STT 消息 (S -> C)

```json
{
  "type": "stt",
  "text": "识别的文本内容",
  "is_final": true,
  "session_id": "uuid-string"
}
```

#### TTS 消息 (S -> C)

```json
{
  "type": "tts",
  "state": "start",
  "session_id": "uuid-string",
  "text": "可选的文本内容"
}
```

**state 字段说明**:
- `start`: 开始播放 TTS
- `stop`: 停止播放 TTS
- `sentence_start`: 开始新的句子

#### LLM 消息 (S -> C)

```json
{
  "type": "llm",
  "role": "assistant",
  "content": "AI 回复内容",
  "emotion": "happy",
  "session_id": "uuid-string"
}
```

**emotion 字段可选值**:
neutral, happy, laughing, funny, sad, angry, crying,
loving, embarrassed, surprised, shocked, thinking, winking,
cool, relaxed, delicious, kissy, confident, sleepy, silly, confused

#### MCP 消息 (S -> C)

```json
{
  "type": "mcp",
  "method": "tools/call",
  "params": {
    "name": "self.audio_speaker.set_volume",
    "arguments": {
      "volume": 80
    }
  },
  "id": "request-id"
}
```

#### System 消息 (S -> C)

```json
{
  "type": "system",
  "command": "reboot",
  "params": {
    "delay": 5
  }
}
```

**command 字段可选值**:
- `reboot`: 重启设备
- `upgrade`: 升级固件
- `config_update`: 更新配置
- `wifi_config`: WiFi 配置 (Linux: network_config)

#### Alert 消息 (S -> C)

```json
{
  "type": "alert",
  "status": 200,
  "message": "提示信息",
  "emotion": "neutral",
  "duration": 3000
}
```

#### Ping/Pong 消息

**Ping (C -> S)**:
```json
{
  "type": "ping",
  "id": 1234567890
}
```

**Pong (S -> C)**:
```json
{
  "type": "pong",
  "id": 1234567890
}
```

### 二进制音频数据

**Opus 数据包格式** (Protocol Version 3):
```
+--------+--------+--------+--------+--------+--------+--------+
| SEQ    | LEN    | Opus Data (0-127 bytes)               |
| (1 byte)| (1 byte)|                                       |
+--------+--------+--------+--------+--------+--------+--------+
```

- `SEQ`: 序列号 (0-255, 循环)
- `LEN`: Opus 数据长度 (0-127)
- `Opus Data`: Opus 编码的音频数据

---

## 主事件循环

### 事件定义

```c
/* 主应用事件 */
typedef enum {
    MAIN_EVENT_SCHEDULE             = (1 << 0),  /* 调度 UI 更新 */
    MAIN_EVENT_SEND_AUDIO           = (1 << 1),  /* 发送音频 */
    MAIN_EVENT_WAKE_WORD_DETECTED   = (1 << 2),  /* 检测到唤醒词 */
    MAIN_EVENT_VAD_CHANGE           = (1 << 3),  /* VAD 状态变化 */
    MAIN_EVENT_AUDIO_TEST_RUNNING   = (1 << 4),  /* 音频测试运行 */
    MAIN_EVENT_WAKE_WORD_RUNNING    = (1 << 5),  /* 唤醒词运行 */
    MAIN_EVENT_CLOCK_TICK           = (1 << 6),  /* 时钟滴答 */
    MAIN_EVENT_NETWORK_CONNECTED    = (1 << 7),  /* 网络已连接 */
    MAIN_EVENT_NETWORK_DISCONNECTED = (1 << 8),  /* 网络断开 */
    MAIN_EVENT_WEBSOCKET_CONNECTED  = (1 << 9),  /* WebSocket 已连接 */
    MAIN_EVENT_WEBSOCKET_DISCONNECTED = (1 << 10), /* WebSocket 断开 */
    MAIN_EVENT_STATE_CHANGED        = (1 << 11), /* 状态变化 */
    MAIN_EVENT_QUIT                 = (1 << 12)  /* 退出 */
} main_event_t;
```

### 主应用结构

```c
/* 主应用 */
typedef struct {
    /* 状态机 */
    state_machine_t state_machine;

    /* 事件组 */
    int event_fd;

    /* 组件 */
    audio_manager_t *audio_manager;
    gui_manager_t *gui_manager;
    config_manager_t *config_manager;
    network_manager_t *network_manager;
    websocket_client_t *websocket_client;
    mcp_server_t *mcp_server;

    /* 定时器 */
    timer_t clock_timer;

    /* 运行状态 */
    bool running;

    /* 同步 */
    pthread_mutex_t mutex;
} application_t;
```

### 主事件循环实现

```c
/* 主事件循环 */
int application_run(application_t *app) {
    struct epoll_event events[16];
    int timeout = -1;

    while (app->running) {
        /* 等待事件 */
        int nfds = epoll_wait(app->epoll_fd, events, 16, timeout);

        if (nfds < 0) {
            if (errno == EINTR) continue;
            LOG_ERROR("epoll_wait failed: %s", strerror(errno));
            break;
        }

        /* 处理事件 */
        for (int i = 0; i < nfds; i++) {
            uint64_t event_data;
            read(events[i].data.fd, &event_data, sizeof(event_data));

            switch (event_data) {
                case MAIN_EVENT_SCHEDULE:
                    application_process_scheduled_callbacks(app);
                    break;

                case MAIN_EVENT_SEND_AUDIO:
                    application_send_audio_packets(app);
                    break;

                case MAIN_EVENT_WAKE_WORD_DETECTED:
                    application_handle_wake_word(app);
                    break;

                case MAIN_EVENT_VAD_CHANGE:
                    application_handle_vad_change(app);
                    break;

                case MAIN_EVENT_CLOCK_TICK:
                    application_update_status_bar(app);
                    break;

                case MAIN_EVENT_NETWORK_CONNECTED:
                    application_start_activation(app);
                    break;

                case MAIN_EVENT_WEBSOCKET_CONNECTED:
                    application_on_websocket_connected(app);
                    break;

                case MAIN_EVENT_WEBSOCKET_DISCONNECTED:
                    application_on_websocket_disconnected(app);
                    break;

                case MAIN_EVENT_STATE_CHANGED:
                    application_on_state_changed(app);
                    break;

                case MAIN_EVENT_QUIT:
                    app->running = false;
                    break;

                default:
                    LOG_WARN("Unknown event: %lu", event_data);
                    break;
            }
        }
    }

    return 0;
}

/* 发送事件 */
int application_send_event(application_t *app, main_event_t event) {
    uint64_t data = event;
    return write(app->event_fd, &data, sizeof(data));
}
```

### 调度回调

```c
/* 调度回调函数 */
typedef void (*scheduled_callback_t)(void *data);

/* 调度项 */
typedef struct {
    scheduled_callback_t callback;
    void *data;
    struct timeval execute_time;
} scheduled_item_t;

/* 调度回调到主线程 */
int application_schedule(application_t *app, scheduled_callback_t callback, void *data) {
    /* 添加到调度队列 */
    /* 触发 MAIN_EVENT_SCHEDULE 事件 */
    return application_send_event(app, MAIN_EVENT_SCHEDULE);
}

/* 处理调度的回调 */
void application_process_scheduled_callbacks(application_t *app) {
    /* 从队列取出并执行回调 */
}
```

---

## 网络管理

### 网络管理器

```c
/* 网络状态 */
typedef enum {
    NETWORK_STATE_DISCONNECTED,
    NETWORK_STATE_CONNECTING,
    NETWORK_STATE_CONNECTED,
    NETWORK_STATE_ERROR
} network_state_t;

/* 网络管理器 */
typedef struct {
    network_state_t state;
    char interface[32];
    pthread_mutex_t mutex;
    network_callback_t callback;
    void *callback_data;
} network_manager_t;

/* 网络状态变化回调 */
typedef void (*network_callback_t)(network_state_t old_state, network_state_t new_state, void *data);

/* 初始化网络管理器 */
int network_manager_init(network_manager_t *mgr, const char *interface);

/* 启动网络连接 */
int network_manager_start(network_manager_t *mgr);

/* 停止网络连接 */
int network_manager_stop(network_manager_t *mgr);

/* 获取网络状态 */
network_state_t network_manager_get_state(network_manager_t *mgr);

/* 检查网络连接 */
bool network_manager_is_connected(network_manager_t *mgr);

/* 获取 IP 地址 */
int network_manager_get_ip(network_manager_t *mgr, char *ip, size_t ip_len);
```

### 网络监控

```c
/* 网络监控线程 */
void* network_monitor_thread(void *arg) {
    network_manager_t *mgr = (network_manager_t *)arg;

    while (mgr->running) {
        /* 检查网络状态 */
        bool connected = network_check_link(mgr->interface);

        pthread_mutex_lock(&mgr->mutex);
        network_state_t old_state = mgr->state;
        network_state_t new_state = connected ? NETWORK_STATE_CONNECTED : NETWORK_STATE_DISCONNECTED;

        if (old_state != new_state) {
            mgr->state = new_state;
            pthread_mutex_unlock(&mgr->mutex);

            /* 通知状态变化 */
            if (mgr->callback) {
                mgr->callback(old_state, new_state, mgr->callback_data);
            }
        } else {
            pthread_mutex_unlock(&mgr->mutex);
        }

        sleep(1);
    }

    return NULL;
}
```

---

## 构建与编译

### CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.10)
project(xiaozhi-linux C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra")

# 第三方库路径
set(MBEDTLS_DIR ${CMAKE_SOURCE_DIR}/third_party/mbedtls)
set(OPUS_DIR ${CMAKE_SOURCE_DIR}/third_party/opus)
set(CJSON_DIR ${CMAKE_SOURCE_DIR}/third_party/cjson)
set(LVGL_DIR ${CMAKE_SOURCE_DIR}/third_party/lvgl)

# 包含目录
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${MBEDTLS_DIR}/include
    ${OPUS_DIR}/include
    ${CJSON_DIR}
    ${LVGL_DIR}
)

# 源文件
file(GLOB_RECURSE SOURCES
    "src/*.c"
    ${MBEDTLS_DIR}/library/*.c
    ${OPUS_DIR}/src/*.c
    ${CJSON_DIR}/*.c
    ${LVGL_DIR}/src/*.c
)

# 可执行文件
add_executable(xiaozhi ${SOURCES})

# 链接库
target_link_libraries(xiaozhi
    asound
    pthread
    m
    rt
    dl
)

# 可选依赖
find_package(PkgConfig)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(DRM libdrm)
    if(DRM_FOUND)
        target_link_libraries(xiaozhi ${DRM_LIBRARIES})
        target_include_directories(xiaozhi PUBLIC ${DRM_INCLUDE_DIRS})
        target_compile_definitions(xiaozhi PRIVATE HAVE_DRM)
    endif()

    pkg_check_modules(GBM gbm)
    if(GBM_FOUND)
        target_link_libraries(xiaozhi ${GBM_LIBRARIES})
        target_include_directories(xiaozhi PUBLIC ${GBM_INCLUDE_DIRS})
        target_compile_definitions(xiaozhi PRIVATE HAVE_GBM)
    endif()

    pkg_check_modules(X11 x11)
    if(X11_FOUND)
        target_link_libraries(xiaozhi ${X11_LIBRARIES})
        target_include_directories(xiaozhi PUBLIC ${X11_INCLUDE_DIRS})
        target_compile_definitions(xiaozhi PRIVATE HAVE_X11)
    endif()
endif()

# 安装
install(TARGETS xiaozhi DESTINATION bin)
install(DIRECTORY assets/ DESTINATION share/xiaozhi/assets)
install(FILES config/xiaozhi.conf DESTINATION etc)
```

### 编译步骤

```bash
# 创建构建目录
mkdir build && cd build

# 配置
cmake ..

# 编译
make

# 安装
sudo make install
```

---

## 运行与使用

### 命令行参数

```bash
xiaozhi [OPTIONS]

选项:
  -server <url>          WebSocket 服务器地址 (默认: wss://api.tenclass.net/xiaozhi/v1/)
  -token <string>        认证令牌 (默认: test-token)
  -device-id <mac>       设备 ID (MAC 地址)
  -board <string>        设备板型号 (默认: generic)
  -version <string>      应用版本号 (默认: 1.0.0)
  -activate-only         仅执行激活流程
  -auto-interaction      启用自动交互模式 (默认: 启用)
  -skip-tls-verify       跳过 TLS 证书验证
  -log-level <level>     日志级别 (debug/info/warn/error)
  -verbose               启用详细日志
  -help                  显示帮助信息
```

### 运行示例

```bash
# 基本运行
./xiaozhi -server wss://api.tenclass.net/xiaozhi/v1/ -token my-token

# 仅激活
./xiaozhi -activate-only -device-id aa:bb:cc:dd:ee:ff

# 调试模式
./xiaozhi -log-level debug -verbose
```

---

---

## 性能优化

### 线程优先级分配

```c
/* 线程优先级定义 */
typedef enum {
    THREAD_PRIORITY_HIGHEST,      /* 主事件循环 */
    THREAD_PRIORITY_AUDIO_INPUT,  /* 音频输入 */
    THREAD_PRIORITY_HIGH,         /* 高优先级任务 */
    THREAD_PRIORITY_NORMAL,       /* 普通任务 */
    THREAD_PRIORITY_LOW,          /* 低优先级任务 */
    THREAD_PRIORITY_LOWEST        /* 后台任务 */
} thread_priority_t;

/* 设置线程优先级 */
int thread_set_priority(pthread_t thread, thread_priority_t priority);
```

**推荐优先级分配**:
```
Main Task:        HIGHEST  - 主事件循环
Audio Input:      AUDIO_INPUT - 音频输入
Audio Output:     NORMAL   - 音频输出
LVGL Task:        NORMAL   - UI 渲染
Opus Codec:       LOW      - 编解码
Heartbeat:        LOWEST   - 心跳
Reconnect:        LOWEST   - 重连
```

### 内存优化

```c
/* 内存池配置 */
#define MEMORY_POOL_SIZE      (64 * 1024)  /* 64KB */
#define FRAME_BUFFER_SIZE     (4 * 1024)   /* 4KB */
#define RX_BUFFER_SIZE        (8 * 1024)   /* 8KB */
#define TX_BUFFER_SIZE        (8 * 1024)   /* 8KB */

/* 环形缓冲区 */
typedef struct {
    uint8_t *buffer;
    size_t size;
    size_t read_pos;
    size_t write_pos;
    size_t count;
    pthread_mutex_t mutex;
} ring_buffer_t;

/* 初始化环形缓冲区 */
int ring_buffer_init(ring_buffer_t *rb, size_t size);

/* 写入数据 */
int ring_buffer_write(ring_buffer_t *rb, const uint8_t *data, size_t len);

/* 读取数据 */
int ring_buffer_read(ring_buffer_t *rb, uint8_t *data, size_t len);
```

### CPU 优化

- 使用 DMA 传输音频数据 (ALSA hw params)
- 降低轮询频率，使用事件驱动 (epoll)
- 优化 WebSocket 帧处理 (批量处理)
- 使用 SIMD 指令优化掩码计算 (如果可用)

### 网络优化

```c
/* TCP 优化选项 */
int tcp_set_optimizations(int fd) {
    int flag = 1;
    /* 禁用 Nagle 算法 */
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag));

    /* 启用 TCP_KEEPALIVE */
    int keepalive = 1;
    setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &keepalive, sizeof(keepalive));

    /* 设置缓冲区大小 */
    int buf_size = 64 * 1024;
    setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &buf_size, sizeof(buf_size));
    setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &buf_size, sizeof(buf_size));

    return 0;
}
```

### LVGL 性能优化

```c
/* LVGL 性能配置 */
#define LV_USE_FREETYPE 0        /* 使用内置字体 */
#define LV_FONT_MONTSERRAT_16 1  /* 使用标准字体 */
#define LV_USE_MALLOC 1          /* 使用标准 malloc */
#define LV_MEM_SIZE (32U * 1024U) /* 内存池大小 */

/* 启用双缓冲 (防止撕裂) */
#define LV_USE_DISPLAY_FB 1

/* 优化刷新率 */
#define LV_DEF_REFR_PERIOD 30   /* 30ms 刷新周期 */
```

---

## 调试与日志

### 内存优化

```c
/* 内存池配置 */
#define MEMORY_POOL_SIZE      (64 * 1024)  // 64KB
#define FRAME_BUFFER_SIZE     (4 * 1024)   // 4KB
#define RX_BUFFER_SIZE        (8 * 1024)   // 8KB
#define TX_BUFFER_SIZE        (8 * 1024)   // 8KB

/* 环形缓冲区 */
typedef struct {
    uint8_t *buffer;
    size_t size;
    size_t read_pos;
    size_t write_pos;
    size_t count;
} ring_buffer_t;

/* 初始化环形缓冲区 */
int ring_buffer_init(ring_buffer_t *rb, size_t size);

/* 写入数据 */
int ring_buffer_write(ring_buffer_t *rb, const uint8_t *data, size_t len);

/* 读取数据 */
int ring_buffer_read(ring_buffer_t *rb, uint8_t *data, size_t len);
```

### CPU 优化

- 使用 DMA 传输音频数据
- 降低轮询频率，使用事件驱动
- 优化 WebSocket 帧处理
- 使用 SIMD 指令优化掩码计算

### 网络优化

- 启用 TCP_NODELAY
- 使用 Nagle 算法优化
- 合理设置缓冲区大小
- 批量发送小帧

---

## 调试与日志

### 日志系统

```c
/* 日志级别 */
typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_FATAL
} log_level_t;

/* 日志配置 */
typedef struct {
    log_level_t level;
    bool console_output;
    bool file_output;
    char log_file[256];
    size_t max_file_size;
    int max_backup_files;
    bool colored_output;
    bool show_timestamp;
    bool show_file_line;
} log_config_t;

/* 日志宏 */
#define LOG_DEBUG(fmt, ...) log_write(LOG_LEVEL_DEBUG, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)  log_write(LOG_LEVEL_INFO, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)  log_write(LOG_LEVEL_WARN, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) log_write(LOG_LEVEL_ERROR, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_FATAL(fmt, ...) log_write(LOG_LEVEL_FATAL, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

/* 日志输出 */
void log_write(log_level_t level, const char *file, int line, const char *fmt, ...);

/* 初始化日志系统 */
int log_init(const log_config_t *config);

/* 设置日志级别 */
void log_set_level(log_level_t level);
```

### 调试模式

```c
/* 调试开关 */
#ifdef DEBUG
    #define DEBUG_PRINT(fmt, ...) printf("[DEBUG] " fmt "\n", ##__VA_ARGS__)
#else
    #define DEBUG_PRINT(fmt, ...) ((void)0)
#endif

/* WebSocket 帧转储 */
void websocket_frame_dump(const ws_frame_t *frame);

/* 数据包转储 */
void packet_dump(const uint8_t *data, size_t len);

/* 状态机转储 */
void state_machine_dump(state_machine_t *sm);

/* 内存统计 */
void memory_stats_dump(void);
```

### 性能监控

```c
/* 性能计数器 */
typedef struct {
    uint64_t total_packets;
    uint64_t total_bytes;
    uint64_t error_packets;
    uint64_t retransmit_packets;
    double avg_latency_ms;
    double packet_loss_rate;
} performance_stats_t;

/* 获取性能统计 */
int performance_get_stats(performance_stats_t *stats);

/* 重置性能统计 */
void performance_reset_stats(void);

/* 打印性能报告 */
void performance_print_report(void);
```

### 崩溃处理

```c
/* 崩溃处理 */
typedef void (*crash_handler_t)(int signo, siginfo_t *info, void *context);

/* 注册崩溃处理程序 */
int crash_handler_register(crash_handler_t handler);

/* 默认崩溃处理程序 */
void crash_handler_default(int signo, siginfo_t *info, void *context);

/* 生成崩溃转储 */
void crash_generate_dump(const char *dump_file);
```

---

## 测试

---

## 测试

### 单元测试

```c
/* WebSocket 测试 */
void test_websocket_handshake(void);
void test_websocket_frame_create(void);
void test_websocket_frame_parse(void);
void test_websocket_mask_unmask(void);

/* Opus 测试 */
void test_opus_encode_decode(void);
void test_opus_codec_quality(void);

/* 消息处理测试 */
void test_message_parse_hello(void);
void test_message_parse_stt(void);
void test_message_parse_tts(void);
void test_message_parse_llm(void);
void test_message_parse_mcp(void);

/* 状态机测试 */
void test_state_machine_transition(void);
void test_state_machine_invalid_transition(void);

/* 配置管理测试 */
void test_config_load_save(void);
void test_config_validation(void);

/* MCP 测试 */
void test_mcp_tools_list(void);
void test_mcp_tool_call(void);
```

### 集成测试

```
1. 连接测试
   - TLS 握手测试
   - WebSocket 握手测试
   - Hello 消息交换测试

2. 音频测试
   - 录音功能测试
   - 播放功能测试
   - Opus 编解码测试
   - 实时音频流测试

3. 功能测试
   - 完整对话流程测试
   - 自动交互模式测试
   - 心跳与重连测试
   - MCP 工具调用测试

4. GUI 测试
   - LVGL 渲染测试
   - 主题切换测试
   - 表情显示测试
   - 输入处理测试

5. 压力测试
   - 长时间运行测试
   - 内存泄漏检测
   - CPU 占用监控
   - 网络异常恢复测试
```

### 测试框架

使用 **Check** 框架进行单元测试:

```c
#include <check.h>

START_TEST(test_websocket_handshake) {
    /* 测试代码 */
    ws_frame_t frame;
    int ret = ws_generate_handshake_key(key, sizeof(key));
    ck_assert_int_eq(ret, 0);
}
END_TEST

Suite *websocket_suite(void) {
    Suite *s = suite_create("WebSocket");
    TCase *tc_core = tcase_create("Core");
    tcase_add_test(tc_core, test_websocket_handshake);
    suite_add_tcase(s, tc_core);
    return s;
}
```

---

## 部署与安装

### 系统服务配置

**systemd 服务文件** (`/etc/systemd/system/xiaozhi.service`):
```ini
[Unit]
Description=XiaoZhi Voice Assistant
After=network.target sound.target

[Service]
Type=simple
User=xiaozhi
Group=xiaozhi
ExecStart=/usr/bin/xiaozhi -config /etc/xiaozhi.conf
Restart=on-failure
RestartSec=5

# 安全设置
NoNewPrivileges=true
PrivateTmp=true
ProtectSystem=strict
ProtectHome=true
ReadWritePaths=/var/lib/xiaozhi

[Install]
WantedBy=multi-user.target
```

### 设备权限配置

**ALSA 设备权限** (`/etc/udev/rules.d/99-xiaozhi-audio.rules`):
```
# XiaoZhi 音频设备权限
SUBSYSTEM=="sound", GROUP="audio", MODE="0660"
```

**Framebuffer 设备权限** (`/etc/udev/rules.d/99-xiaozhi-fb.rules`):
```
# XiaoZhi Framebuffer 设备权限
KERNEL=="fb0", GROUP="video", MODE="0660"
```

### 用户和组创建

```bash
# 创建用户和组
sudo useradd -r -s /bin/false -d /var/lib/xiaozhi xiaozhi
sudo usermod -a -G audio xiaozhi
sudo usermod -a -G video xiaozhi

# 创建目录
sudo mkdir -p /var/lib/xiaozhi
sudo mkdir -p /var/log/xiaozhi
sudo chown xiaozhi:xiaozhi /var/lib/xiaozhi
sudo chown xiaozhi:xiaozhi /var/log/xiaozhi
```

---

## 故障排除

### 常见问题

**1. 音频设备无法打开**
```bash
# 检查 ALSA 设备
aplay -l
arecord -l

# 检查用户权限
groups $USER

# 添加到 audio 组
sudo usermod -a -G audio $USER
```

**2. Framebuffer 无法访问**
```bash
# 检查 Framebuffer 设备
ls -l /dev/fb*

# 检查用户权限
groups $USER

# 添加到 video 组
sudo usermod -a -G video $USER
```

**3. 网络连接失败**
```bash
# 检查网络接口
ip link show

# 检查网络连接
ping api.tenclass.net

# 检查 DNS
nslookup api.tenclass.net
```

**4. 内存不足**
```bash
# 检查内存使用
free -h

# 检查进程内存
ps aux | grep xiaozhi

# 使用 valgrind 检测内存泄漏
valgrind --leak-check=full /usr/bin/xiaozhi
```

### 调试日志

```bash
# 启用调试日志
xiaozhi -log-level debug -verbose

# 查看系统日志
journalctl -u xiaozhi -f

# 查看内核日志
dmesg | tail
```

---

## 版本历史

### 集成测试

```
1. 连接测试
   - TLS 握手测试
   - WebSocket 握手测试
   - Hello 消息交换测试

2. 音频测试
   - 录音功能测试
   - 播放功能测试
   - Opus 编解码测试
   - 实时音频流测试

3. 功能测试
   - 完整对话流程测试
   - 自动交互模式测试
   - 心跳与重连测试
   - IoT 控制测试

4. 压力测试
   - 长时间运行测试
   - 内存泄漏检测
   - CPU 占用监控
   - 网络异常恢复测试
```

---

## 附录

### 相关文档

- [XIAOZHI-ESP-V1.0.md](./XIAOZHI-ESP-V1.0.md) - ESP32 需求文档
- lwIP 官方文档: https://www.nongnu.org/lwip/2_1_x/
- Mbed TLS 官方文档: https://tls.mbed.org/
- libopus 文档: https://opus-codec.org/
- ALSA 项目: https://www.alsa-project.org/
- LVGL 文档: https://docs.lvgl.io/

### 参考资源

**WebSocket 协议**:
- RFC 6455: https://tools.ietf.org/html/rfc6455

**Opus 编解码**:
- RFC 6716: https://tools.ietf.org/html/rfc6716

**MCP 协议**:
- Model Context Protocol: https://modelcontextprotocol.io/

### 版本历史

| 版本 | 日期 | 说明 |
|------|------|------|
| V1.1 | 2026-03-05 | Linux 实现技术规范，完整功能 |

---

*文档最后更新: 2026-03-05*
