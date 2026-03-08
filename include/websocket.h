#ifndef XIAOZHI_WEBSOCKET_H
#define XIAOZHI_WEBSOCKET_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "tls.h"

#ifdef __cplusplus
extern "C" {
#endif

/* WebSocket 帧头 */
typedef struct __attribute__((packed)) {
    unsigned int opcode: 4;      /* 4 bits: 帧类型 */
    unsigned int rsv3: 1;        /* 1 bit: 保留 */
    unsigned int rsv2: 1;        /* 1 bit: 保留 */
    unsigned int rsv1: 1;        /* 1 bit: 保留 */
    unsigned int fin: 1;         /* 1 bit: 是否最后一帧 */

    unsigned int payload_len: 7; /* 7 bits: 负载长度 */
    unsigned int mask: 1;        /* 1 bit: 是否使用掩码 */
} ws_frame_header_t;

/* 操作码定义 */
#define WS_OPCODE_CONTINUATION  0x0
#define WS_OPCODE_TEXT         0x1
#define WS_OPCODE_BINARY        0x2
#define WS_OPCODE_CLOSE         0x8
#define WS_OPCODE_PING          0x9
#define WS_OPCODE_PONG          0xA

/* WebSocket 状态 */
typedef enum {
    WS_STATE_CONNECTING = 0,
    WS_STATE_OPEN       = 1,
    WS_STATE_CLOSING    = 2,
    WS_STATE_CLOSED     = 3
} ws_state_t;

/* WebSocket 连接 */
typedef struct {
    tls_connection_t tls;
    ws_state_t state;
    char rx_buffer[8192];
    size_t rx_len;
} websocket_connection_t;

/* WebSocket 连接 */
int ws_connect(
    websocket_connection_t *ws,
    const char *url,
    const char *token,
    const char *device_id,
    const char *client_id
);

/* 发送文本帧 */
int ws_send_text(websocket_connection_t *ws, const char *text);

/* 发送二进制帧 */
int ws_send_binary(websocket_connection_t *ws, const uint8_t *data, size_t len);

/* 接收帧 */
int ws_recv_frame(websocket_connection_t *ws, char *data, size_t data_len, int *opcode);

/* 关闭 WebSocket 连接 */
void ws_close(websocket_connection_t *ws);

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_WEBSOCKET_H */
