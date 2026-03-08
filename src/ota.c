#include "ota.h"
#include "http.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cjson/cJSON.h>

/* 发送 OTA 激活请求 */
int ota_send_activation_request(
    const char *server_url,
    const char *token,
    const device_info_t *device,
    ota_activation_response_t *response
) {
    http_response_t http_resp;

    if (!server_url || !device || !response) {
        return -1;
    }

    memset(response, 0, sizeof(ota_activation_response_t));

    /* 构建请求数据 - 匹配 Go 版本格式 */
    char request_data[2048];
    int len = snprintf(request_data, sizeof(request_data),
        "{"
        "\"flash_size\": 16777216,"
        "\"minimum_free_heap_size\": 8318916,"
        "\"mac_address\": \"%s\","
        "\"chip_model_name\": \"%s\","
        "\"chip_info\": {"
        "\"model\": 9,"
        "\"cores\": 8,"
        "\"revision\": 2,"
        "\"features\": 18"
        "},"
        "\"application\": {"
        "\"name\": \"xiaozhi\","
        "\"version\": \"%s\","
        "\"idf_version\": \"v5.3.2\""
        "},"
        "\"partition_table\": [],"
        "\"ota\": {"
        "\"label\": \"factory\""
        "},"
        "\"board\": {"
        "\"type\": \"%s\","
        "\"mac\": \"%s\""
        "}"
        "}",
        device->mac_address,
        device->chip_model,
        device->app_version,
        device->board_type,
        device->mac_address
    );

    if (len < 0 || len >= (int)sizeof(request_data)) {
        fprintf(stderr, "Request data too large\n");
        return -1;
    }

    /* 发送 POST 请求 - 使用设备自定义头 */
    http_headers_t hdrs = {
        .device_id = device->mac_address,
        .app_version = device->app_version,
        .chip_model = device->chip_model,
        .board_type = device->board_type
    };

    if (http_post_json_with_device_headers(server_url, request_data, &hdrs, &http_resp) != 0) {
        return -1;
    }

    (void)token;  /* token 暂时不使用 */

    /* 解析响应 */
    cJSON *json = cJSON_Parse(http_resp.data);
    free(http_resp.data);

    if (!json) {
        fprintf(stderr, "Failed to parse activation response\n");
        return -1;
    }

    /* 解析 firmware 信息 */
    cJSON *firmware = cJSON_GetObjectItem(json, "firmware");
    if (firmware) {
        cJSON *url = cJSON_GetObjectItem(firmware, "url");
        cJSON *version = cJSON_GetObjectItem(firmware, "version");
        if (url && cJSON_IsString(url)) {
            strncpy(response->firmware.url, url->valuestring, sizeof(response->firmware.url) - 1);
        }
        if (version && cJSON_IsString(version)) {
            strncpy(response->firmware.version, version->valuestring, sizeof(response->firmware.version) - 1);
        }
    }

    /* 解析 mqtt 信息 */
    cJSON *mqtt = cJSON_GetObjectItem(json, "mqtt");
    if (mqtt) {
        cJSON *client_id = cJSON_GetObjectItem(mqtt, "client_id");
        cJSON *endpoint = cJSON_GetObjectItem(mqtt, "endpoint");
        cJSON *password = cJSON_GetObjectItem(mqtt, "password");
        cJSON *publish_topic = cJSON_GetObjectItem(mqtt, "publish_topic");
        cJSON *subscribe_topic = cJSON_GetObjectItem(mqtt, "subscribe_topic");
        cJSON *username = cJSON_GetObjectItem(mqtt, "username");

        if (client_id && cJSON_IsString(client_id)) {
            strncpy(response->mqtt.client_id, client_id->valuestring, sizeof(response->mqtt.client_id) - 1);
        }
        if (endpoint && cJSON_IsString(endpoint)) {
            strncpy(response->mqtt.endpoint, endpoint->valuestring, sizeof(response->mqtt.endpoint) - 1);
        }
        if (password && cJSON_IsString(password)) {
            strncpy(response->mqtt.password, password->valuestring, sizeof(response->mqtt.password) - 1);
        }
        if (publish_topic && cJSON_IsString(publish_topic)) {
            strncpy(response->mqtt.publish_topic, publish_topic->valuestring, sizeof(response->mqtt.publish_topic) - 1);
        }
        if (subscribe_topic && cJSON_IsString(subscribe_topic)) {
            strncpy(response->mqtt.subscribe_topic, subscribe_topic->valuestring, sizeof(response->mqtt.subscribe_topic) - 1);
        }
        if (username && cJSON_IsString(username)) {
            strncpy(response->mqtt.username, username->valuestring, sizeof(response->mqtt.username) - 1);
        }
    }

    /* 解析 websocket 信息 */
    cJSON *ws = cJSON_GetObjectItem(json, "websocket");
    if (ws) {
        cJSON *url = cJSON_GetObjectItem(ws, "url");
        cJSON *token_resp = cJSON_GetObjectItem(ws, "token");
        if (url && cJSON_IsString(url)) {
            strncpy(response->websocket.url, url->valuestring, sizeof(response->websocket.url) - 1);
        }
        if (token_resp && cJSON_IsString(token_resp)) {
            strncpy(response->websocket.token, token_resp->valuestring, sizeof(response->websocket.token) - 1);
        }
    }

    /* 解析 server_time */
    cJSON *server_time = cJSON_GetObjectItem(json, "server_time");
    if (server_time) {
        cJSON *timestamp = cJSON_GetObjectItem(server_time, "timestamp");
        cJSON *timezone_offset = cJSON_GetObjectItem(server_time, "timezone_offset");
        if (timestamp && cJSON_IsNumber(timestamp)) {
            response->server_time = timestamp->valuedouble;
        }
        if (timezone_offset && cJSON_IsNumber(timezone_offset)) {
            response->timezone_offset = timezone_offset->valueint;
        }
    }

    cJSON_Delete(json);

    printf("Activation successful!\n");
    printf("  WebSocket URL: %s\n", response->websocket.url);
    printf("  WebSocket Token: %s\n", response->websocket.token);
    printf("  MQTT Endpoint: %s\n", response->mqtt.endpoint);
    printf("  Firmware Version: %s\n", response->firmware.version);

    return 0;
}
