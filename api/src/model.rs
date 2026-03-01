//! JSON response types.

use serde::Serialize;

#[derive(Debug, Serialize)]
pub struct HkResponse {
    pub ok: bool,
    pub vbat_mv: u16,
    #[serde(rename = "temp_01")]
    pub temp_dot1: i16,
    pub uptime_sec: u16,
    pub status: u16,
    #[serde(skip_serializing_if = "String::is_empty")]
    pub status_text: String,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub ccsds: Option<CcsdsDetail>,
}

#[derive(Debug, Serialize)]
pub struct CcsdsDetail {
    pub tm_frame: TmFrameFields,
    pub space_packet: SpacePacketFields,
}

#[derive(Debug, Serialize)]
pub struct TmFrameFields {
    pub tf_version: u16,
    pub scid: u16,
    pub vcid: u8,
    pub ocf_flag: u8,
    pub mc_frame_count: u8,
    pub vc_frame_count: u8,
    pub tf_sec_hdr_flag: u16,
    pub sync_flag: u16,
    pub pkt_order_flag: u16,
    pub seg_len_id: u16,
    pub fhp: u16,
}

#[derive(Debug, Serialize)]
pub struct SpacePacketFields {
    pub version: u16,
    #[serde(rename = "type")]
    pub type_: u16,
    pub sec_hdr_flag: u16,
    pub apid: u16,
    pub seq_flags: u16,
    pub seq_count: u16,
    pub pkt_len_field: u16,
}
