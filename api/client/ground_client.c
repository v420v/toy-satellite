/*
 * 地上局 TCP (host:port) へ TC 送信・TM 受信する C API。
 * cgo で Go から呼び出し、単一バイナリにリンクする。
 */
#include "ground_client.h"
#include "ccsds.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define TC_FRAME_LEN 32

static int read_n(int fd, uint8_t *buf, size_t n) {
    size_t total = 0;
    while (total < n) {
        ssize_t r = read(fd, buf + total, n - total);
        if (r <= 0)
            return -1;
        total += (size_t)r;
    }
    return 0;
}

static void build_tc_frame(const uint8_t *tc_data, uint16_t tc_data_len, uint8_t *out_frame) {
    if (tc_data_len > 16)
        tc_data_len = 16;

    uint8_t sp[6 + 16];
    uint16_t pkt_len_field = (uint16_t)(tc_data_len - 1);
    ccsds_pack_space_packet_primary_header(
        0, 1, 0, 0x010, 0x3, 0, pkt_len_field, sp);
    for (uint16_t i = 0; i < tc_data_len; i++)
        sp[6 + i] = tc_data[i];
    uint16_t sp_len = 6 + tc_data_len;

    static uint8_t mc_frame_count = 0;
    static uint8_t vc_frame_count = 0;
    ccsds_pack_tm_frame_primary_header(
        0, 0x001, 0, 0, mc_frame_count, vc_frame_count,
        0, 0, 0, 0x3, 0, out_frame);
    mc_frame_count++;
    vc_frame_count++;

    uint16_t max_data = TC_FRAME_LEN - 6;
    if (sp_len > max_data)
        sp_len = max_data;
    for (uint16_t i = 0; i < sp_len; i++)
        out_frame[6 + i] = sp[i];
    for (uint16_t i = 6 + sp_len; i < TC_FRAME_LEN; i++)
        out_frame[i] = 0;
}

int GroundGetHK(const char *host, int port, GroundHKResult *out) {
    if (!out)
        return -1;
    out->ok = 0;

    struct addrinfo hints = {0}, *res = NULL;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    char port_str[16];
    snprintf(port_str, sizeof(port_str), "%d", port);
    if (getaddrinfo(host, port_str, &hints, &res) != 0 || !res)
        return -1;

    int sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sock < 0) {
        freeaddrinfo(res);
        return -1;
    }

    if (connect(sock, res->ai_addr, (socklen_t)res->ai_addrlen) < 0) {
        close(sock);
        freeaddrinfo(res);
        return -1;
    }
    freeaddrinfo(res);

    struct timeval tv = { .tv_sec = 5, .tv_usec = 0 };
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    uint8_t tc_data[] = { 0x01 };
    uint8_t tc_frame[TC_FRAME_LEN];
    build_tc_frame(tc_data, (uint16_t)sizeof(tc_data), tc_frame);

    if (write(sock, tc_frame, sizeof(tc_frame)) != (ssize_t)sizeof(tc_frame)) {
        close(sock);
        return -1;
    }

    uint8_t frame[32];
    if (read_n(sock, frame, sizeof(frame)) < 0) {
        close(sock);
        return -1;
    }
    close(sock);

    /* TM Transfer Frame Primary Header */
    ccsds_unpack_tm_frame_primary_header(
        frame,
        &out->tf_version, &out->scid, &out->vcid, &out->ocf_flag,
        &out->mc_frame_count, &out->vc_frame_count,
        &out->tf_sec_hdr_flag, &out->sync_flag, &out->pkt_order_flag,
        &out->seg_len_id, &out->fhp);

    uint8_t *sp = &frame[6];
    ccsds_unpack_space_packet_primary_header(
        sp,
        &out->sp_version, &out->sp_type, &out->sp_sec_hdr_flag, &out->sp_apid,
        &out->sp_seq_flags, &out->sp_seq_count, &out->sp_pkt_len_field);
    uint16_t sp_data_len = (uint16_t)(out->sp_pkt_len_field + 1);

    if (out->sp_apid != 0x002 || sp_data_len < 8) {
        return -1;
    }

    out->vbat_mv    = (uint16_t)((sp[6] << 8) | sp[7]);
    out->temp_01    = (int16_t)((sp[8] << 8) | sp[9]);
    out->uptime_sec = (uint16_t)((sp[10] << 8) | sp[11]);
    out->status     = (uint16_t)((sp[12] << 8) | sp[13]);
    out->ok = 1;
    return 0;
}
