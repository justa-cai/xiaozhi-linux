#ifndef XIAOZHI_MESSAGE_H
#define XIAOZHI_MESSAGE_H

#include <stddef.h>
#include "websocket.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 发送 Hello 消息 */
int send_hello_message(websocket_connection_t *ws);

/* 处理服务器消息 */
int handle_server_message(websocket_connection_t *ws, const char *message);

/* 发送 Ping 消息 */
int send_ping_message(websocket_connection_t *ws);

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_MESSAGE_H */
