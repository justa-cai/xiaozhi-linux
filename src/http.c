#include "http.h"
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/ssl.h>

/* 写回调函数 */
static size_t http_write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total_size = size * nmemb;
    http_response_t *resp = (http_response_t *)userp;

    char *ptr = realloc(resp->data, resp->size + total_size + 1);
    if (!ptr) {
        return 0;
    }

    resp->data = ptr;
    memcpy(resp->data + resp->size, contents, total_size);
    resp->size += total_size;
    resp->data[resp->size] = '\0';

    return total_size;
}

int http_get(
    const char *url,
    const char *token,
    http_response_t *response
) {
    CURL *curl;
    CURLcode res;
    (void)token;  /* 暂时不使用 */

    if (!url || !response) {
        return -1;
    }

    curl = curl_easy_init();
    if (!curl) {
        return -1;
    }

    response->data = malloc(1);
    response->data[0] = '\0';
    response->size = 0;

    /* 设置 URL */
    curl_easy_setopt(curl, CURLOPT_URL, url);

    /* 设置 CA 证书路径 */
    curl_easy_setopt(curl, CURLOPT_CAINFO, "/etc/ssl/certs/ca-certificates.crt");

    /* 设置超时 */
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);

    /* 设置请求头 */
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Accept: application/json");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    /* 设置写回调 */
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);

    /* 执行请求 */
    res = curl_easy_perform(curl);

    curl_slist_free_all(headers);

    if (res != CURLE_OK) {
        fprintf(stderr, "HTTP request failed: %s\n", curl_easy_strerror(res));
        free(response->data);
        response->data = NULL;
        response->size = 0;
        curl_easy_cleanup(curl);
        return -1;
    }

    /* 获取 HTTP 状态码 */
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    curl_easy_cleanup(curl);

    if (http_code != 200) {
        fprintf(stderr, "HTTP error: %ld\n", http_code);
        free(response->data);
        response->data = NULL;
        response->size = 0;
        return -1;
    }

    return 0;
}

int http_post_json_with_device_headers(
    const char *url,
    const char *json_data,
    const http_headers_t *hdrs,
    http_response_t *response
) {
    CURL *curl;
    CURLcode res;

    if (!url || !json_data || !response) {
        return -1;
    }

    curl = curl_easy_init();
    if (!curl) {
        return -1;
    }

    response->data = malloc(1);
    response->data[0] = '\0';
    response->size = 0;

    /* 设置 URL */
    curl_easy_setopt(curl, CURLOPT_URL, url);

    /* 设置 CA 证书路径 */
    curl_easy_setopt(curl, CURLOPT_CAINFO, "/etc/ssl/certs/ca-certificates.crt");

    /* 设置超时 */
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);

    /* 设置 POST 数据 */
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_data);

    /* 设置请求头 - 匹配 Go 版本 */
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, "Accept: application/json");
    headers = curl_slist_append(headers, "User-Agent: XiaoZhi-linux/1.0");

    if (hdrs) {
        if (hdrs->device_id) {
            char header[256];
            snprintf(header, sizeof(header), "Device-Id: %s", hdrs->device_id);
            headers = curl_slist_append(headers, header);
        }
        if (hdrs->app_version) {
            char header[256];
            snprintf(header, sizeof(header), "App-Version: %s", hdrs->app_version);
            headers = curl_slist_append(headers, header);
        }
        if (hdrs->chip_model) {
            char header[256];
            snprintf(header, sizeof(header), "Chip-Model: %s", hdrs->chip_model);
            headers = curl_slist_append(headers, header);
        }
        if (hdrs->board_type) {
            char header[256];
            snprintf(header, sizeof(header), "Board-Type: %s", hdrs->board_type);
            headers = curl_slist_append(headers, header);
        }
    }

    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    /* 设置写回调 */
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);

    /* 执行请求 */
    res = curl_easy_perform(curl);

    curl_slist_free_all(headers);

    if (res != CURLE_OK) {
        fprintf(stderr, "HTTP POST failed: %s\n", curl_easy_strerror(res));
        free(response->data);
        response->data = NULL;
        response->size = 0;
        curl_easy_cleanup(curl);
        return -1;
    }

    /* 获取 HTTP 状态码 */
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    curl_easy_cleanup(curl);

    if (http_code != 200 && http_code != 201) {
        fprintf(stderr, "HTTP error: %ld\n", http_code);
        free(response->data);
        response->data = NULL;
        response->size = 0;
        return -1;
    }

    return 0;
}

int http_post_json(
    const char *url,
    const char *token,
    const char *json_data,
    http_response_t *response
) {
    CURL *curl;
    CURLcode res;

    if (!url || !json_data || !response) {
        return -1;
    }

    curl = curl_easy_init();
    if (!curl) {
        return -1;
    }

    response->data = malloc(1);
    response->data[0] = '\0';
    response->size = 0;

    /* 设置 URL */
    curl_easy_setopt(curl, CURLOPT_URL, url);

    /* 设置 CA 证书路径 */
    curl_easy_setopt(curl, CURLOPT_CAINFO, "/etc/ssl/certs/ca-certificates.crt");

    /* 设置超时 */
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);

    /* 设置 POST 数据 */
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_data);

    /* 设置请求头 */
    struct curl_slist *headers = NULL;
    if (token) {
        char auth_header[256];
        snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", token);
        headers = curl_slist_append(headers, auth_header);
    }
    headers = curl_slist_append(headers, "Content-Type: application/json");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    /* 设置写回调 */
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);

    /* 执行请求 */
    res = curl_easy_perform(curl);

    curl_slist_free_all(headers);

    if (res != CURLE_OK) {
        fprintf(stderr, "HTTP POST failed: %s\n", curl_easy_strerror(res));
        free(response->data);
        response->data = NULL;
        response->size = 0;
        curl_easy_cleanup(curl);
        return -1;
    }

    /* 获取 HTTP 状态码 */
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    curl_easy_cleanup(curl);

    if (http_code != 200 && http_code != 201) {
        fprintf(stderr, "HTTP error: %ld\n", http_code);
        free(response->data);
        response->data = NULL;
        response->size = 0;
        return -1;
    }

    return 0;
}

void http_response_free(http_response_t *response) {
    if (!response) {
        return;
    }
    if (response->data) {
        free(response->data);
        response->data = NULL;
    }
    response->size = 0;
}
