#ifndef GROUND_CLIENT_H
#define GROUND_CLIENT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 衛星 HK 取得結果。Go が JSON に変換する。
 * detail 用の CCSDS フィールドは ok 時のみ有効。 */
typedef struct {
    int ok;           /* 1=成功, 0=失敗 */
    uint16_t vbat_mv;
    int16_t temp_01;  /* 0.1°C 単位 */
    uint16_t uptime_sec;
    uint16_t status;

    /* CCSDS 詳細 (ok のときのみ利用) */
    /* TM Transfer Frame Primary Header */
    uint16_t tf_version;
    uint16_t scid;
    uint8_t vcid;
    uint8_t ocf_flag;
    uint8_t mc_frame_count;
    uint8_t vc_frame_count;
    uint16_t tf_sec_hdr_flag;
    uint16_t sync_flag;
    uint16_t pkt_order_flag;
    uint16_t seg_len_id;
    uint16_t fhp;
    /* TM Space Packet Primary Header */
    uint16_t sp_version;
    uint16_t sp_type;
    uint16_t sp_sec_hdr_flag;
    uint16_t sp_apid;
    uint16_t sp_seq_flags;
    uint16_t sp_seq_count;
    uint16_t sp_pkt_len_field;
} GroundHKResult;

/* 地上局 (host:port) に接続し、TC 0x01(HK取得) を送って TM を解析し out に書き込む。
 * 戻り値: 0=成功, -1=失敗 */
int GroundGetHK(const char *host, int port, GroundHKResult *out);

#ifdef __cplusplus
}
#endif

#endif /* GROUND_CLIENT_H */
