#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT      14560
#define BUF_SIZE  512
#define STX_V2    0xFD
#define MSG_GLOBAL_POSITION_INT 33

typedef struct {
    uint8_t  stx;
    uint8_t  len;
    uint8_t  incompat_flags;
    uint8_t  compat_flags;
    uint8_t  seq;
    uint8_t  sysid;
    uint8_t  compid;
    uint8_t  msgid_low;
    uint8_t  msgid_mid;
    uint8_t  msgid_hi;
} __attribute__((packed)) mavlink_header_t;

typedef struct {
    uint32_t time_boot_ms;
    int32_t  lat;
    int32_t  lon;
    int32_t  alt;
    int32_t  relative_alt;
    int16_t  vx;
    int16_t  vy;
    int16_t  vz;
    uint16_t hdg;
} __attribute__((packed)) global_position_int_t;

int main(void) {
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) { perror("socket"); return 1; }

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port   = htons(PORT),
        .sin_addr.s_addr = INADDR_ANY
    };

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); return 1;
    }

    printf("Listening on UDP :%d for MAVLink v2...\n", PORT);

    uint8_t buf[BUF_SIZE];
    while (1) {
        ssize_t n = recvfrom(fd, buf, BUF_SIZE, 0, NULL, NULL);
        if (n < 0) { perror("recvfrom"); break; }
        if (n < 10 || buf[0] != STX_V2) continue;

        mavlink_header_t *hdr = (mavlink_header_t *)buf;
        uint32_t msgid = hdr->msgid_low
                       | (hdr->msgid_mid << 8)
                       | (hdr->msgid_hi  << 16);

        if (msgid == MSG_GLOBAL_POSITION_INT && hdr->len >= 28) {
            global_position_int_t *gpi =
                (global_position_int_t *)(buf + 10);

            printf("GPS | lat=%11.7f  lon=%11.7f  alt=%.1fm  hdg=%.1f\n",
                   gpi->lat / 1e7,
                   gpi->lon / 1e7,
                   gpi->alt / 1000.0,
                   gpi->hdg / 100.0);
        }
    }

    close(fd);
    return 0;
}
