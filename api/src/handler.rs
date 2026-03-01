//! HTTP handler for each endpoint.

use axum::{http::StatusCode, response::IntoResponse, Json};

use crate::config;
use crate::ffi;
use crate::model::{CcsdsDetail, HkResponse, SpacePacketFields, TmFrameFields};

pub async fn health() -> impl IntoResponse {
    ([(axum::http::header::CONTENT_TYPE, "application/json")], r#"{"status":"ok"}"#)
}

pub async fn handle_hk() -> impl IntoResponse {
    let host = config::ground_host();
    let port = config::ground_port();

    let mut status = StatusCode::OK;
    let resp = match ffi::get_hk(&host, port) {
        Ok(r) => {
            let status_text = if r.status == 0 {
                "OK".to_string()
            } else {
                "check".to_string()
            };
            let ccsds = if r.ok != 0 {
                Some(CcsdsDetail {
                    tm_frame: TmFrameFields {
                        tf_version: r.tf_version,
                        scid: r.scid,
                        vcid: r.vcid,
                        ocf_flag: r.ocf_flag,
                        mc_frame_count: r.mc_frame_count,
                        vc_frame_count: r.vc_frame_count,
                        tf_sec_hdr_flag: r.tf_sec_hdr_flag,
                        sync_flag: r.sync_flag,
                        pkt_order_flag: r.pkt_order_flag,
                        seg_len_id: r.seg_len_id,
                        fhp: r.fhp,
                    },
                    space_packet: SpacePacketFields {
                        version: r.sp_version,
                        type_: r.sp_type,
                        sec_hdr_flag: r.sp_sec_hdr_flag,
                        apid: r.sp_apid,
                        seq_flags: r.sp_seq_flags,
                        seq_count: r.sp_seq_count,
                        pkt_len_field: r.sp_pkt_len_field,
                    },
                })
            } else {
                None
            };
            HkResponse {
                ok: r.ok != 0,
                vbat_mv: r.vbat_mv,
                temp_dot1: r.temp_01,
                uptime_sec: r.uptime_sec,
                status: r.status,
                status_text,
                ccsds,
            }
        }
        Err(_) => {
            status = StatusCode::BAD_GATEWAY;
            HkResponse {
                ok: false,
                vbat_mv: 0,
                temp_dot1: 0,
                uptime_sec: 0,
                status: 0,
                status_text: String::new(),
                ccsds: None,
            }
        }
    };

    (status, Json(resp))
}
