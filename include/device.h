#ifndef XIAOZHI_DEVICE_H
#define XIAOZHI_DEVICE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 设备信息 */
typedef struct {
    char mac_address[18];        /* MAC 地址 */
    char client_id[37];          /* UUID */
    char board_type[32];         /* 板型号 */
    char app_version[16];        /* 版本号 */
    char chip_model[32];         /* 芯片型号 */
} device_info_t;

/* 获取 MAC 地址 */
int device_get_mac_address(char *mac_out, size_t mac_len);

/* 生成 UUID */
int device_generate_uuid(char *uuid_out, size_t uuid_len);

/* 初始化设备信息 */
int device_init_info(device_info_t *device);

#ifdef __cplusplus
}
#endif

#endif /* XIAOZHI_DEVICE_H */
