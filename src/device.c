#include "device.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <errno.h>

int device_get_mac_address(char *mac_out, size_t mac_len) {
    struct ifreq ifr;
    int sock;

    if (!mac_out || mac_len < 18) {
        return -1;
    }

    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (sock < 0) {
        perror("socket");
        return -1;
    }

    /* 尝试多个网络接口 */
    const char *interfaces[] = {"eth0", "ens33", "enp0s3", "enp5s0", "wlan0", "wlp2s0", "wlp4s0"};
    bool found = false;

    for (size_t i = 0; i < sizeof(interfaces) / sizeof(interfaces[0]); i++) {
        strncpy(ifr.ifr_name, interfaces[i], IFNAMSIZ - 1);

        if (ioctl(sock, SIOCGIFHWADDR, &ifr) >= 0) {
            found = true;
            break;
        }
    }

    if (!found) {
        /* 如果没有找到，使用 eth0 (会失败但返回错误) */
        strncpy(ifr.ifr_name, "eth0", IFNAMSIZ - 1);
        if (ioctl(sock, SIOCGIFHWADDR, &ifr) < 0) {
            perror("ioctl SIOCGIFHWADDR");
            close(sock);
            return -1;
        }
    }

    close(sock);

    unsigned char *hwaddr = (unsigned char *)ifr.ifr_hwaddr.sa_data;
    snprintf(mac_out, mac_len, "%02x:%02x:%02x:%02x:%02x:%02x",
             hwaddr[0], hwaddr[1], hwaddr[2], hwaddr[3], hwaddr[4], hwaddr[5]);

    return 0;
}

int device_generate_uuid(char *uuid_out, size_t uuid_len) {
    unsigned char uuid_bytes[16];
    FILE *urandom;

    if (!uuid_out || uuid_len < 37) {
        return -1;
    }

    urandom = fopen("/dev/urandom", "rb");
    if (!urandom) {
        perror("fopen /dev/urandom");
        return -1;
    }

    size_t read_count = fread(uuid_bytes, 1, 16, urandom);
    fclose(urandom);

    if (read_count != 16) {
        return -1;
    }

    /* 设置版本和变体 */
    uuid_bytes[6] = (uuid_bytes[6] & 0x0F) | 0x40;  /* 版本 4 */
    uuid_bytes[8] = (uuid_bytes[8] & 0x3F) | 0x80;  /* 变体 */

    snprintf(uuid_out, uuid_len,
             "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
             uuid_bytes[0], uuid_bytes[1], uuid_bytes[2], uuid_bytes[3],
             uuid_bytes[4], uuid_bytes[5], uuid_bytes[6], uuid_bytes[7],
             uuid_bytes[8], uuid_bytes[9], uuid_bytes[10], uuid_bytes[11],
             uuid_bytes[12], uuid_bytes[13], uuid_bytes[14], uuid_bytes[15]);

    return 0;
}

int device_init_info(device_info_t *device) {
    if (!device) {
        return -1;
    }

    memset(device, 0, sizeof(device_info_t));

    if (device_get_mac_address(device->mac_address, sizeof(device->mac_address)) != 0) {
        fprintf(stderr, "Failed to get MAC address\n");
        return -1;
    }

    if (device_generate_uuid(device->client_id, sizeof(device->client_id)) != 0) {
        fprintf(stderr, "Failed to generate UUID\n");
        return -1;
    }

    strncpy(device->board_type, "linux-generic", sizeof(device->board_type) - 1);
    strncpy(device->app_version, "1.0.0", sizeof(device->app_version) - 1);
    strncpy(device->chip_model, "x86_64", sizeof(device->chip_model) - 1);

    return 0;
}
