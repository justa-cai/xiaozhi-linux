#ifndef XIAOZHI_HTTP_H
#define XIAOZHI_HTTP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* HTTP 响应结构 */
typedef struct {
    char *data;
    size_t size;
} http_response_t;

/* HTTP 自定义头 */
typedef struct {
    const char *device_id;
    const char *app_version;
    const char *chip_model;
    const char *board_type;
} http_headers_t;

/* 发送 HTTP GET 请求 */
int http_get(
    const char *url,
    const char *token,
    http_response_t *response
);

/* 发送 HTTP POST 请求 (JSON) - 带设备自定义头 */
int http_post_json_with_device_headers(
    const char *url,
    const char *json_data,
    const http_headers_t *headers,
    http_response_t *response
);

/* 发送 HTTP POST 请求 (JSON) */
int http_post_json(
    const char *url,
    const char *token,
    const char *json_data,
    http_response_t *response
);

/* 释放 HTTP 响应 */
void http_response_free(http_response_t *response);

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_HTTP_H */
