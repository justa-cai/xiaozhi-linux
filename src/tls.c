#include "tls.h"
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

int tls_init(tls_connection_t *conn, const tls_config_t *config) {
    if (!conn || !config) {
        return -1;
    }

    /* 初始化 OpenSSL */
    SSL_library_init();
    SSL_load_error_strings();
    OpenSSL_add_all_algorithms();

    /* 创建 SSL 上下文 */
    const SSL_METHOD *method = TLS_client_method();
    conn->ctx = SSL_CTX_new(method);
    if (!conn->ctx) {
        ERR_print_errors_fp(stderr);
        return -1;
    }

    /* 加载 CA 证书 */
    if (config->ca_file && config->verify_cert) {
        if (SSL_CTX_load_verify_locations(conn->ctx, config->ca_file, NULL) != 1) {
            ERR_print_errors_fp(stderr);
            SSL_CTX_free(conn->ctx);
            return -1;
        }
        SSL_CTX_set_verify(conn->ctx, SSL_VERIFY_PEER, NULL);
    } else {
        SSL_CTX_set_verify(conn->ctx, SSL_VERIFY_NONE, NULL);
    }

    /* 加载客户端证书和私钥 */
    if (config->cert_file && config->key_file) {
        if (SSL_CTX_use_certificate_file(conn->ctx, config->cert_file, SSL_FILETYPE_PEM) != 1) {
            ERR_print_errors_fp(stderr);
            SSL_CTX_free(conn->ctx);
            return -1;
        }
        if (SSL_CTX_use_PrivateKey_file(conn->ctx, config->key_file, SSL_FILETYPE_PEM) != 1) {
            ERR_print_errors_fp(stderr);
            SSL_CTX_free(conn->ctx);
            return -1;
        }
    }

    /* 设置超时 */
    if (config->timeout_sec > 0) {
        SSL_CTX_set_timeout(conn->ctx, config->timeout_sec);
    }

    conn->ssl = NULL;
    conn->sock_fd = -1;
    conn->connected = false;

    return 0;
}

int tls_connect(tls_connection_t *conn, const char *host, uint16_t port) {
    if (!conn || !host) {
        return -1;
    }

    char port_str[6];

    /* 创建 socket */
    conn->sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (conn->sock_fd < 0) {
        perror("socket");
        return -1;
    }

    /* 解析地址 */
    snprintf(port_str, sizeof(port_str), "%u", port);
    struct addrinfo hints = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
    };
    struct addrinfo *result;

    if (getaddrinfo(host, port_str, &hints, &result) != 0) {
        perror("getaddrinfo");
        close(conn->sock_fd);
        return -1;
    }

    /* 连接服务器 */
    if (connect(conn->sock_fd, result->ai_addr, result->ai_addrlen) != 0) {
        perror("connect");
        freeaddrinfo(result);
        close(conn->sock_fd);
        return -1;
    }
    freeaddrinfo(result);

    /* 创建 SSL 连接 */
    conn->ssl = SSL_new(conn->ctx);
    if (!conn->ssl) {
        ERR_print_errors_fp(stderr);
        close(conn->sock_fd);
        return -1;
    }

    SSL_set_fd(conn->ssl, conn->sock_fd);

    /* 设置 SNI 主机名 */
    SSL_set_tlsext_host_name(conn->ssl, host);

    /* SSL 握手 */
    if (SSL_connect(conn->ssl) != 1) {
        ERR_print_errors_fp(stderr);
        SSL_free(conn->ssl);
        conn->ssl = NULL;
        close(conn->sock_fd);
        return -1;
    }

    /* 验证证书 */
    if (SSL_get_verify_result(conn->ssl) != X509_V_OK) {
        fprintf(stderr, "Certificate verification failed\n");
        SSL_shutdown(conn->ssl);
        SSL_free(conn->ssl);
        conn->ssl = NULL;
        close(conn->sock_fd);
        return -1;
    }

    conn->connected = true;
    return 0;
}

ssize_t tls_send(tls_connection_t *conn, const void *data, size_t len) {
    if (!conn || !conn->connected || !conn->ssl || !data) {
        return -1;
    }

    int ret = SSL_write(conn->ssl, data, len);
    if (ret <= 0) {
        int err = SSL_get_error(conn->ssl, ret);
        if (err == SSL_ERROR_ZERO_RETURN || err == SSL_ERROR_SYSCALL) {
            conn->connected = false;
        }
        return -1;
    }
    return ret;
}

ssize_t tls_recv(tls_connection_t *conn, void *buf, size_t len) {
    if (!conn || !conn->connected || !conn->ssl || !buf) {
        return -1;
    }

    int ret = SSL_read(conn->ssl, buf, len);
    if (ret <= 0) {
        int err = SSL_get_error(conn->ssl, ret);
        if (err == SSL_ERROR_ZERO_RETURN || err == SSL_ERROR_SYSCALL) {
            conn->connected = false;
        }
        return -1;
    }
    return ret;
}

void tls_close(tls_connection_t *conn) {
    if (!conn) {
        return;
    }

    /* 设置 socket 为非阻塞模式 */
    if (conn->sock_fd >= 0) {
        int flags = fcntl(conn->sock_fd, F_GETFL, 0);
        if (flags != -1) {
            fcntl(conn->sock_fd, F_SETFL, flags | O_NONBLOCK);
        }
    }

    /* 尝试优雅关闭，但不阻塞 */
    if (conn->ssl) {
        SSL_shutdown(conn->ssl);
    }

    /* 关闭 socket */
    if (conn->sock_fd >= 0) {
        close(conn->sock_fd);
        conn->sock_fd = -1;
    }

    conn->connected = false;
}

void tls_cleanup(tls_connection_t *conn) {
    if (!conn) {
        return;
    }

    if (conn->ssl) {
        SSL_free(conn->ssl);
        conn->ssl = NULL;
    }
    if (conn->ctx) {
        SSL_CTX_free(conn->ctx);
        conn->ctx = NULL;
    }
    conn->sock_fd = -1;
    conn->connected = false;
}
