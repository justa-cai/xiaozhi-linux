#include "message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cjson/cJSON.h>

/* 发送 Hello 消息 */
int send_hello_message(websocket_connection_t *ws) {
    if (!ws) {
        return -1;
    }

    const char *hello_msg =
        "{"
        "\"type\": \"hello\","
        "\"version\": 1,"
        "\"transport\": \"websocket\","
        "\"audio_params\": {"
        "\"format\": \"opus\","
        "\"sample_rate\": 16000,"
        "\"channels\": 1,"
        "\"frame_duration\": 60"
        "}"
        "}";

    printf("[MSG] Sending Hello: %s\n", hello_msg);
    return ws_send_text(ws, hello_msg);
}

/* 发送 Ping 消息 */
int send_ping_message(websocket_connection_t *ws) {
    if (!ws) {
        return -1;
    }

    const char *ping_msg = "{\"type\": \"ping\", \"id\": 12345}";
    return ws_send_text(ws, ping_msg);
}

/* 处理服务器消息 */
int handle_server_message(websocket_connection_t *ws, const char *message) {
    cJSON *json;
    cJSON *type_item;
    const char *type;

    if (!ws || !message) {
        return -1;
    }

    json = cJSON_Parse(message);
    if (!json) {
        fprintf(stderr, "Failed to parse message: %s\n", message);
        return -1;
    }

    type_item = cJSON_GetObjectItem(json, "type");
    if (!type_item || !cJSON_IsString(type_item)) {
        fprintf(stderr, "Missing 'type' field\n");
        cJSON_Delete(json);
        return -1;
    }

    type = type_item->valuestring;

    if (strcmp(type, "hello") == 0) {
        printf("Received: Hello message (handshake confirmed)\n");
        cJSON_Delete(json);
        return 1;  /* 返回 1 表示收到 hello，应该退出 */
    }
    else if (strcmp(type, "pong") == 0) {
        printf("Received: Pong message\n");
    }
    else if (strcmp(type, "ping") == 0) {
        printf("Received: Ping message, sending Pong\n");
        /* 自动回复 Pong */
        const char *pong_msg = "{\"type\": \"pong\"}";
        ws_send_text(ws, pong_msg);
    }
    else if (strcmp(type, "stt") == 0) {
        cJSON *text_item = cJSON_GetObjectItem(json, "text");
        if (text_item && cJSON_IsString(text_item)) {
            printf("STT: %s\n", text_item->valuestring);
        }
    }
    else if (strcmp(type, "tts") == 0) {
        cJSON *state_item = cJSON_GetObjectItem(json, "state");
        if (state_item && cJSON_IsString(state_item)) {
            printf("TTS State: %s\n", state_item->valuestring);
        }
    }
    else if (strcmp(type, "llm") == 0) {
        cJSON *content_item = cJSON_GetObjectItem(json, "content");
        if (content_item && cJSON_IsString(content_item)) {
            printf("LLM: %s\n", content_item->valuestring);
        }
    }
    else if (strcmp(type, "error") == 0) {
        cJSON *code_item = cJSON_GetObjectItem(json, "code");
        cJSON *msg_item = cJSON_GetObjectItem(json, "message");
        fprintf(stderr, "Error: ");
        if (code_item) {
            fprintf(stderr, "code=%d ", code_item->valueint);
        }
        if (msg_item && cJSON_IsString(msg_item)) {
            fprintf(stderr, "%s", msg_item->valuestring);
        }
        fprintf(stderr, "\n");
    }
    else {
        printf("Received: %s message\n", type);
    }

    cJSON_Delete(json);
    return 0;
}
