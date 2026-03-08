#ifndef XIAOZHI_TLS_H
#define XIAOZHI_TLS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* SSL 上下文和连接的前向声明 */
typedef struct ssl_st SSL;
typedef struct ssl_ctx_st SSL_CTX;

/* TLS 配置 */
typedef struct {
    const char *ca_file;           /* CA 证书文件 */
    const char *cert_file;         /* 客户端证书文件 (可选) */
    const char *key_file;          /* 客户端私钥文件 (可选) */
    bool verify_cert;             /* 是否验证证书 */
    int timeout_sec;              /* 连接超时 (秒) */
} tls_config_t;

/* TLS 连接 */
typedef struct {
    SSL *ssl;                     /* OpenSSL SSL 对象 */
    SSL_CTX *ctx;                 /* OpenSSL SSL 上下文 */
    int sock_fd;                  /* 底层 socket 文件描述符 */
    bool connected;               /* 连接状态 */
} tls_connection_t;

/* 初始化 TLS 连接 */
int tls_init(tls_connection_t *conn, const tls_config_t *config);

/* TLS 连接到服务器 */
int tls_connect(tls_connection_t *conn, const char *host, uint16_t port);

/* 发送数据 */
ssize_t tls_send(tls_connection_t *conn, const void *data, size_t len);

/* 接收数据 */
ssize_t tls_recv(tls_connection_t *conn, void *buf, size_t len);

/* 关闭连接 */
void tls_close(tls_connection_t *conn);

/* 释放资源 */
void tls_cleanup(tls_connection_t *conn);

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_TLS_H */
