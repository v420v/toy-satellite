//! FFI to call GroundGetHK from C.

use std::ffi::CString;
use std::os::raw::{c_char, c_int};

#[repr(C)]
pub struct GroundHKResult {
    pub ok: c_int,
    pub vbat_mv: u16,
    pub temp_01: i16,
    pub uptime_sec: u16,
    pub status: u16,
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
    pub sp_version: u16,
    pub sp_type: u16,
    pub sp_sec_hdr_flag: u16,
    pub sp_apid: u16,
    pub sp_seq_flags: u16,
    pub sp_seq_count: u16,
    pub sp_pkt_len_field: u16,
}

extern "C" {
    /* Connect to ground (host:port) and send TC 0x01 (HK get) to parse TM. */
    /* Return: 0=success, -1=failure */
    fn GroundGetHK(host: *const c_char, port: c_int, out: *mut GroundHKResult) -> c_int;
}

pub fn get_hk(host: &str, port: i32) -> Result<GroundHKResult, i32> {
    let host_c = CString::new(host).expect("host CString");
    let mut result = std::mem::MaybeUninit::<GroundHKResult>::uninit();
    let ret = unsafe { GroundGetHK(host_c.as_ptr(), port, result.as_mut_ptr()) };
    if ret == 0 {
        Ok(unsafe { result.assume_init() })
    } else {
        Err(ret as i32)
    }
}
