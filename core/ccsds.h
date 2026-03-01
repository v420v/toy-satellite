// 共通 CCSDS プロトコル処理（パケット/フレームのヘッダ組み立て・分解）
// 依存: stdint.h のみ。組み込み/ホストの両方から利用可能。
//
// プロトコル構造 (CCSDS 133.0-B / 132.0-B):
//
//   ┌─────────────────────────────────────────────────────────────┐
//   │              TM/TC Transfer Frame (132.0-B)                 │
//   │  ┌────────────────────────────────────────────────────────┐ │
//   │  │ Primary Header (6 octets)                              │ │
//   │  │  [0-1] version(2) SCID(10) VCID(3) OCF(1)              │ │
//   │  │  [2]   MC frame count                                  │ │
//   │  │  [3]   VC frame count                                  │ │
//   │  │  [4-5] TF Data Field Status (sec_hdr,sync,pkt_ord,     │ │
//   │  │        seg_len_id, FHP)                                │ │
//   │  └────────────────────────────────────────────────────────┘ │
//   │  ┌────────────────────────────────────────────────────────┐ │
//   │  │ Data Field = Space Packet (133.0-B)                    │ │
//   │  │  ┌──────────────────────────────────────────────────┐  │ │
//   │  │  │ Primary Header (6 octets)                        │  │ │
//   │  │  │  [0-1] version(3) type(1) secHdr(1) APID(11)     │  │ │
//   │  │  │  [2-3] seqFlags(2) seqCount(14)                  │  │ │
//   │  │  │  [4-5] packet length (16) = data_len - 1         │  │ │
//   │  │  └──────────────────────────────────────────────────┘  │ │
//   │  │  ┌──────────────────────────────────────────────────┐  │ │
//   │  │  │ User Data (HK payload, TC cmd, etc.)             │  │ │
//   │  │  └──────────────────────────────────────────────────┘  │ │
//   │  └────────────────────────────────────────────────────────┘ │
//   └─────────────────────────────────────────────────────────────┘
//

#pragma once

#include <stdint.h>

// Space Packet Primary Header (6 octets) — CCSDS 133.0-B
//   Octet 0-1: [version 3b][type 1b][secHdr 1b][APID 11b]
//   Octet 2-3: [seqFlags 2b][seqCount 14b]
//   Octet 4-5: [packet length 16b] (data length - 1)
static inline void ccsds_pack_space_packet_primary_header(
    uint16_t version,
    uint16_t type,
    uint16_t secHdrFlag,
    uint16_t apid,
    uint16_t seqFlags,
    uint16_t seqCount,
    uint16_t pktLenField,
    uint8_t out[6])
{
    uint16_t first_two = 0;
    first_two |= (version   & 0x7)   << 13;
    first_two |= (type      & 0x1)   << 12;
    first_two |= (secHdrFlag& 0x1)   << 11;
    first_two |= (apid      & 0x7FF);

    uint16_t seq = 0;
    seq |= (seqFlags & 0x3) << 14;
    seq |= (seqCount & 0x3FFF);

    out[0] = (first_two >> 8) & 0xFF;
    out[1] = first_two        & 0xFF;
    out[2] = (seq >> 8) & 0xFF;
    out[3] = seq        & 0xFF;
    out[4] = (pktLenField >> 8) & 0xFF;
    out[5] = pktLenField        & 0xFF;
}

static inline void ccsds_unpack_space_packet_primary_header(
    const uint8_t in[6],
    uint16_t *version,
    uint16_t *type,
    uint16_t *secHdrFlag,
    uint16_t *apid,
    uint16_t *seqFlags,
    uint16_t *seqCount,
    uint16_t *pktLenField)
{
    uint16_t first_two = (uint16_t)((in[0] << 8) | in[1]);
    uint16_t seq       = (uint16_t)((in[2] << 8) | in[3]);
    uint16_t len       = (uint16_t)((in[4] << 8) | in[5]);

    if (version)    *version    = (first_two >> 13) & 0x7;
    if (type)       *type       = (first_two >> 12) & 0x1;
    if (secHdrFlag) *secHdrFlag = (first_two >> 11) & 0x1;
    if (apid)       *apid       = first_two & 0x7FF;
    if (seqFlags)   *seqFlags   = (seq >> 14) & 0x3;
    if (seqCount)   *seqCount   = seq & 0x3FFF;
    if (pktLenField)*pktLenField= len;
}

// TM Transfer Frame Primary Header (6 octets) — CCSDS 132.0-B-3
//   Octet 0-1: [TF version 2b][SCID 10b][VCID 3b][OCF 1b]
//   Octet 2:   MC frame count
//   Octet 3: VC frame count
//   Octet 4-5: [tf_sec_hdr 1b][sync 1b][pkt_order 1b][seg_len_id 2b][FHP 11b]
static inline void ccsds_pack_tm_frame_primary_header(
    uint16_t tf_version,
    uint16_t scid,
    uint8_t  vcid,
    uint8_t  ocf_flag,
    uint8_t  mc_frame_count,
    uint8_t  vc_frame_count,
    uint16_t tf_sec_hdr_flag,
    uint16_t sync_flag,
    uint16_t pkt_order_flag,
    uint16_t seg_len_id,
    uint16_t fhp,
    uint8_t out[6])
{
    uint16_t header0 = 0;
    header0 |= (tf_version & 0x3)   << 14;
    header0 |= (scid       & 0x3FF) << 4;
    header0 |= (vcid       & 0x7)   << 1;
    header0 |= (ocf_flag   & 0x1);

    uint16_t df_status = 0;
    df_status |= (tf_sec_hdr_flag & 0x1) << 15;
    df_status |= (sync_flag       & 0x1) << 14;
    df_status |= (pkt_order_flag  & 0x1) << 13;
    df_status |= (seg_len_id      & 0x3) << 11;
    df_status |= (fhp             & 0x7FF);

    out[0] = (header0 >> 8) & 0xFF;
    out[1] = header0        & 0xFF;
    out[2] = mc_frame_count;
    out[3] = vc_frame_count;
    out[4] = (df_status >> 8) & 0xFF;
    out[5] = df_status        & 0xFF;
}

static inline void ccsds_unpack_tm_frame_primary_header(
    const uint8_t in[6],
    uint16_t *tf_version,
    uint16_t *scid,
    uint8_t  *vcid,
    uint8_t  *ocf_flag,
    uint8_t  *mc_frame_count,
    uint8_t  *vc_frame_count,
    uint16_t *tf_sec_hdr_flag,
    uint16_t *sync_flag,
    uint16_t *pkt_order_flag,
    uint16_t *seg_len_id,
    uint16_t *fhp)
{
    uint16_t header0  = (uint16_t)((in[0] << 8) | in[1]);
    uint16_t dfStatus = (uint16_t)((in[4] << 8) | in[5]);

    if (tf_version)      *tf_version      = (header0 >> 14) & 0x3;
    if (scid)            *scid            = (header0 >> 4)  & 0x3FF;
    if (vcid)            *vcid            = (uint8_t)((header0 >> 1) & 0x7);
    if (ocf_flag)        *ocf_flag        = (uint8_t)(header0 & 0x1);
    if (mc_frame_count)  *mc_frame_count  = in[2];
    if (vc_frame_count)  *vc_frame_count  = in[3];
    if (tf_sec_hdr_flag) *tf_sec_hdr_flag = (dfStatus >> 15) & 0x1;
    if (sync_flag)       *sync_flag       = (dfStatus >> 14) & 0x1;
    if (pkt_order_flag)  *pkt_order_flag  = (dfStatus >> 13) & 0x1;
    if (seg_len_id)      *seg_len_id      = (dfStatus >> 11) & 0x3;
    if (fhp)             *fhp             = dfStatus & 0x7FF;
}

