#ifndef XIAOZHI_OTA_H
#define XIAOZHI_OTA_H

#include <stddef.h>
#include <stdint.h>
#include "device.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MQTT 信息 */
typedef struct {
    char client_id[256];
    char endpoint[128];
    char password[256];
    char publish_topic[128];
    char subscribe_topic[128];
    char username[256];
} mqtt_info_t;

/* Firmware 信息 */
typedef struct {
    char url[512];
    char version[32];
} firmware_info_t;

/* WebSocket 信息 */
typedef struct {
    char url[256];
    char token[256];
} websocket_info_t;

/* OTA 激活响应 */
typedef struct {
    firmware_info_t firmware;
    mqtt_info_t mqtt;
    websocket_info_t websocket;
    int64_t server_time;
    int32_t timezone_offset;
} ota_activation_response_t;

/* 发送 OTA 激活请求 */
int ota_send_activation_request(
    const char *server_url,
    const char *token,
    const device_info_t *device,
    ota_activation_response_t *response
);

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_OTA_H */
