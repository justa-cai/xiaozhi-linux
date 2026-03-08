#define _GNU_SOURCE
#include "websocket.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <openssl/evp.h>

/* 掩码/反掩码 */
static void ws_mask_payload(uint8_t *data, size_t len, const uint8_t *mask) {
    for (size_t i = 0; i < len; i++) {
        data[i] ^= mask[i % 4];
    }
}

/* 生成 Sec-WebSocket-Key */
static int ws_generate_handshake_key(char *key_out, size_t key_len) {
    (void)key_len;
    unsigned char random_bytes[16];
    FILE *urandom = fopen("/dev/urandom", "rb");
    if (!urandom) {
        return -1;
    }
    fread(random_bytes, 1, 16, urandom);
    fclose(urandom);

    /* Base64 编码 */
    EVP_ENCODE_CTX *ctx = EVP_ENCODE_CTX_new();
    int out_len = 0;
    EVP_EncodeInit(ctx);
    EVP_EncodeUpdate(ctx, (unsigned char*)key_out, &out_len, random_bytes, 16);
    int final_len = 0;
    EVP_EncodeFinal(ctx, (unsigned char*)key_out + out_len, &final_len);
    EVP_ENCODE_CTX_free(ctx);

    /* 移除换行符 */
    char *newline = strchr(key_out, '\n');
    if (newline) *newline = '\0';

    return 0;
}

/* 构建 HTTP Upgrade 请求 */
static int ws_build_handshake_request(
    const char *host,
    uint16_t port,
    const char *path,
    const char *token,
    const char *device_id,
    const char *client_id,
    char *request_out,
    size_t request_len
) {
    (void)port;
    char key[32];
    if (ws_generate_handshake_key(key, sizeof(key)) != 0) {
        return -1;
    }

    int ret = snprintf(request_out, request_len,
        "GET %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: %s\r\n"
        "Sec-WebSocket-Version: 13\r\n"
        "Authorization: Bearer %s\r\n"
        "Protocol-Version: 1\r\n"
        "Device-Id: %s\r\n"
        "Client-Id: %s\r\n"
        "\r\n",
        path, host, key, token, device_id, client_id
    );

    printf("[WS] Handshake request:\n%s\n", request_out);

    return (ret < 0 || ret >= (int)request_len) ? -1 : 0;
}

/* 解析服务器响应 */
static int ws_parse_handshake_response(const char *response, size_t response_len) {
    (void)response_len;
    /* 检查 HTTP 状态码 */
    if (strncmp(response, "HTTP/1.1 101", 12) != 0 &&
        strncmp(response, "HTTP/1.0 101", 12) != 0) {
        fprintf(stderr, "Invalid HTTP status: %.12s\n", response);
        return -1;
    }

    /* 检查 Upgrade 头 - 不区分大小写 */
    if (strcasestr(response, "Upgrade:") == NULL ||
        strcasestr(response, "websocket") == NULL) {
        fprintf(stderr, "Missing Upgrade header\n");
        return -1;
    }

    /* 检查 Connection 头 - 不区分大小写 */
    if (strcasestr(response, "Connection:") == NULL ||
        strcasestr(response, "upgrade") == NULL) {
        fprintf(stderr, "Missing Connection header\n");
        return -1;
    }

    return 0;
}

/* WebSocket 连接 */
int ws_connect(
    websocket_connection_t *ws,
    const char *url,
    const char *token,
    const char *device_id,
    const char *client_id
) {
    if (!ws || !url || !token || !device_id || !client_id) {
        return -1;
    }

    /* 解析 URL: wss://host:port/path */
    char host[256] = {0};
    uint16_t port = 443;
    char path[512] = "/";

    if (strncmp(url, "wss://", 6) == 0) {
        const char *p = url + 6;
        const char *slash = strchr(p, '/');
        const char *colon = strchr(p, ':');

        if (colon && (!slash || colon < slash)) {
            size_t host_len = colon - p;
            if (host_len >= sizeof(host)) host_len = sizeof(host) - 1;
            strncpy(host, p, host_len);
            port = atoi(colon + 1);

            if (slash) {
                strncpy(path, slash, sizeof(path) - 1);
            }
        } else if (slash) {
            size_t host_len = slash - p;
            if (host_len >= sizeof(host)) host_len = sizeof(host) - 1;
            strncpy(host, p, host_len);
            strncpy(path, slash, sizeof(path) - 1);
        } else {
            strncpy(host, p, sizeof(host) - 1);
        }
    } else {
        fprintf(stderr, "Only wss:// scheme is supported\n");
        return -1;
    }

    /* 初始化 TLS */
    tls_config_t tls_conf = {
        .ca_file = "/etc/ssl/certs/ca-certificates.crt",
        .cert_file = NULL,
        .key_file = NULL,
        .verify_cert = true,
        .timeout_sec = 10
    };

    if (tls_init(&ws->tls, &tls_conf) != 0) {
        return -1;
    }

    /* 连接服务器 */
    if (tls_connect(&ws->tls, host, port) != 0) {
        tls_cleanup(&ws->tls);
        return -1;
    }

    /* 构建握手请求 */
    char request[1024];
    if (ws_build_handshake_request(host, port, path, token, device_id, client_id,
                                   request, sizeof(request)) != 0) {
        tls_close(&ws->tls);
        tls_cleanup(&ws->tls);
        return -1;
    }

    /* 发送握手请求 */
    size_t request_len = strlen(request);
    if (tls_send(&ws->tls, request, request_len) != (ssize_t)request_len) {
        tls_close(&ws->tls);
        tls_cleanup(&ws->tls);
        return -1;
    }

    /* 接收响应 */
    char response[1024];
    ssize_t n = tls_recv(&ws->tls, response, sizeof(response) - 1);
    if (n <= 0) {
        fprintf(stderr, "Failed to receive handshake response\n");
        tls_close(&ws->tls);
        tls_cleanup(&ws->tls);
        return -1;
    }
    response[n] = '\0';

    printf("[WS] Handshake response:\n%s\n", response);

    /* 解析响应 */
    if (ws_parse_handshake_response(response, n) != 0) {
        fprintf(stderr, "Invalid handshake response:\n%s\n", response);
        tls_close(&ws->tls);
        tls_cleanup(&ws->tls);
        return -1;
    }

    ws->state = WS_STATE_OPEN;
    ws->rx_len = 0;

    printf("WebSocket connected to %s\n", url);
    return 0;
}

/* 发送文本帧 */
int ws_send_text(websocket_connection_t *ws, const char *text) {
    if (!ws || !text) {
        return -1;
    }

    if (ws->state != WS_STATE_OPEN) {
        return -1;
    }

    size_t text_len = strlen(text);
    uint8_t frame_header[14];
    uint8_t mask_key[4];
    size_t header_len = 0;

    /* 生成掩码键 */
    FILE *urandom = fopen("/dev/urandom", "rb");
    if (urandom) {
        fread(mask_key, 1, 4, urandom);
        fclose(urandom);
    } else {
        /* 如果随机数生成失败，使用固定值 */
        mask_key[0] = 0x12;
        mask_key[1] = 0x34;
        mask_key[2] = 0x56;
        mask_key[3] = 0x78;
    }

    /* 构建帧头 */
    frame_header[0] = 0x81;  /* FIN + TEXT opcode */

    if (text_len < 126) {
        frame_header[1] = 0x80 | text_len;  /* MASK + payload length */
        header_len = 2;
    } else if (text_len < 65536) {
        frame_header[1] = 0x80 | 126;  /* MASK + extended length */
        frame_header[2] = (text_len >> 8) & 0xFF;
        frame_header[3] = text_len & 0xFF;
        header_len = 4;
    } else {
        /* 不支持超大帧 */
        return -1;
    }

    /* 添加掩码键 */
    memcpy(frame_header + header_len, mask_key, 4);
    header_len += 4;

    /* 发送帧头 */
    if (tls_send(&ws->tls, frame_header, header_len) != (ssize_t)header_len) {
        return -1;
    }

    /* 掩码并发送负载数据 */
    uint8_t masked_data[256];
    size_t remaining = text_len;
    size_t offset = 0;

    while (remaining > 0) {
        size_t chunk = (remaining > sizeof(masked_data)) ? sizeof(masked_data) : remaining;

        for (size_t i = 0; i < chunk; i++) {
            masked_data[i] = text[offset + i] ^ mask_key[(offset + i) % 4];
        }

        if (tls_send(&ws->tls, masked_data, chunk) != (ssize_t)chunk) {
            return -1;
        }

        offset += chunk;
        remaining -= chunk;
    }

    printf("[WS] Sent masked frame: %zu bytes\n", text_len);

    return 0;
}

/* 发送二进制帧 */
int ws_send_binary(websocket_connection_t *ws, const uint8_t *data, size_t len) {
    if (!ws || !data) {
        return -1;
    }

    if (ws->state != WS_STATE_OPEN) {
        return -1;
    }

    uint8_t frame_header[14];
    uint8_t mask_key[4];
    size_t header_len = 0;

    /* 生成掩码键 */
    FILE *urandom = fopen("/dev/urandom", "rb");
    if (urandom) {
        fread(mask_key, 1, 4, urandom);
        fclose(urandom);
    } else {
        /* 如果随机数生成失败，使用固定值 */
        mask_key[0] = 0x12;
        mask_key[1] = 0x34;
        mask_key[2] = 0x56;
        mask_key[3] = 0x78;
    }

    /* 构建帧头 */
    frame_header[0] = 0x82;  /* FIN + BINARY opcode */

    if (len < 126) {
        frame_header[1] = 0x80 | len;  /* MASK + payload length */
        header_len = 2;
    } else if (len < 65536) {
        frame_header[1] = 0x80 | 126;  /* MASK + extended length */
        frame_header[2] = (len >> 8) & 0xFF;
        frame_header[3] = len & 0xFF;
        header_len = 4;
    } else {
        /* 不支持超大帧 */
        return -1;
    }

    /* 添加掩码键 */
    memcpy(frame_header + header_len, mask_key, 4);
    header_len += 4;

    /* 发送帧头 */
    if (tls_send(&ws->tls, frame_header, header_len) != (ssize_t)header_len) {
        return -1;
    }

    /* 掩码并发送负载数据 */
    uint8_t masked_data[4096];
    size_t remaining = len;
    size_t offset = 0;

    while (remaining > 0) {
        size_t chunk = (remaining > sizeof(masked_data)) ? sizeof(masked_data) : remaining;

        for (size_t i = 0; i < chunk; i++) {
            masked_data[i] = data[offset + i] ^ mask_key[(offset + i) % 4];
        }

        if (tls_send(&ws->tls, masked_data, chunk) != (ssize_t)chunk) {
            return -1;
        }

        offset += chunk;
        remaining -= chunk;
    }

    return 0;
}

/* 接收帧 */
int ws_recv_frame(websocket_connection_t *ws, char *data, size_t data_len, int *opcode) {
    if (!ws || !data || !opcode) {
        return -1;
    }

    if (ws->state != WS_STATE_OPEN) {
        return -1;
    }

    /* 接收帧头前 2 字节 */
    uint8_t header[2];
    ssize_t n = tls_recv(&ws->tls, header, 2);
    if (n <= 0) {
        return -1;
    }

    bool fin = (header[0] & 0x80) != 0;
    (void)fin;  /* 保留以备将来使用 */
    *opcode = header[0] & 0x0F;
    bool masked = (header[1] & 0x80) != 0;
    uint64_t payload_len = header[1] & 0x7F;

    /* 读取扩展长度 */
    if (payload_len == 126) {
        uint8_t ext_len[2];
        n = tls_recv(&ws->tls, ext_len, 2);
        if (n != 2) return -1;
        payload_len = (ext_len[0] << 8) | ext_len[1];
    } else if (payload_len == 127) {
        uint8_t ext_len[8];
        n = tls_recv(&ws->tls, ext_len, 8);
        if (n != 8) return -1;
        /* 简化处理：不支持超大帧 */
        return -1;
    }

    /* 读取掩码键 (客户端接收的帧应该没有掩码) */
    uint8_t mask_key[4] = {0};
    if (masked) {
        n = tls_recv(&ws->tls, mask_key, 4);
        if (n != 4) return -1;
    }

    /* 读取负载数据 */
    if (payload_len >= data_len) {
        return -1;
    }

    size_t total_recv = 0;
    while (total_recv < payload_len) {
        n = tls_recv(&ws->tls, data + total_recv, payload_len - total_recv);
        if (n <= 0) return -1;
        total_recv += n;
    }

    /* 反掩码 */
    if (masked) {
        ws_mask_payload((uint8_t*)data, payload_len, mask_key);
    }

    data[payload_len] = '\0';

    /* 调试输出 */
    printf("[WS] Received frame: opcode=%d, len=%zu\n", *opcode, payload_len);
    if (payload_len > 0 && *opcode == WS_OPCODE_TEXT) {
        printf("[WS] Text: %s\n", data);
    }

    /* 处理关闭帧 */
    if (*opcode == WS_OPCODE_CLOSE) {
        printf("[WS] Received CLOSE frame\n");
        ws->state = WS_STATE_CLOSING;
        /* 发送关闭响应 */
        uint8_t close_frame[2] = {0x88, 0x00};
        tls_send(&ws->tls, close_frame, 2);
        return 0;
    }

    /* 处理 Ping 帧 */
    if (*opcode == WS_OPCODE_PING) {
        printf("[WS] Received PING, sending PONG\n");
        /* 自动回复 Pong */
        uint8_t pong_header = 0x8A;
        tls_send(&ws->tls, &pong_header, 1);
        tls_send(&ws->tls, data, payload_len);
        return ws_recv_frame(ws, data, data_len, opcode);  /* 继续接收 */
    }

    return payload_len;
}

/* 关闭 WebSocket 连接 */
void ws_close(websocket_connection_t *ws) {
    if (!ws) {
        return;
    }

    if (ws->state == WS_STATE_OPEN) {
        /* 发送关闭帧 */
        uint8_t close_frame[2] = {0x88, 0x00};
        tls_send(&ws->tls, close_frame, 2);
        ws->state = WS_STATE_CLOSING;
    }

    tls_close(&ws->tls);
    tls_cleanup(&ws->tls);
    ws->state = WS_STATE_CLOSED;
}
