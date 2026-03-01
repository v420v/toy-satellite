//! TCP ブリッジ: 地上局 Renode UART2 (12346) ↔ 衛星 Renode UART2 (12347)
//! 双方向にバイト列を中継する。片方切断時は再接続を試行する。

use std::io::{Read, Write};
use std::net::TcpStream;
use std::thread;
use std::time::Duration;

const GROUND_PORT: u16 = 12346;    // 地上局 Renode UART2
const SATELLITE_PORT: u16 = 12347; // 衛星 Renode UART2
const HOST: &str = "127.0.0.1";
const BUF_SIZE: usize = 256;

fn connect(port: u16) -> Option<TcpStream> {
    let addr = format!("{}:{}", HOST, port);
    TcpStream::connect(&addr)
        .map_err(|e| eprintln!("[bridge] connect {}: {}", addr, e))
        .ok()
}

/// 一方方向の転送。読みで EOF/エラーなら false を返す。
fn forward(mut read: TcpStream, mut write: TcpStream) -> bool {
    let mut buf = [0u8; BUF_SIZE];
    loop {
        match read.read(&mut buf) {
            Ok(0) => return false,
            Ok(n) => {
                if write.write_all(&buf[..n]).is_err() {
                    return false;
                }
                write.flush().ok();
            }
            Err(_) => return false,
        }
    }
}

fn run_bridge(ground: TcpStream, satellite: TcpStream) {
    let g = ground.try_clone().expect("ground try_clone");
    let s = satellite.try_clone().expect("satellite try_clone");

    let t1 = thread::spawn(move || forward(ground, s));
    let t2 = thread::spawn(move || forward(satellite, g));

    t1.join().ok();
    t2.join().ok();
}

fn main() {
    loop {
        let ground = match connect(GROUND_PORT) {
            Some(s) => {
                eprintln!("[bridge] connected to ground (port {})", GROUND_PORT);
                s
            }
            None => {
                thread::sleep(Duration::from_secs(1));
                continue;
            }
        };

        let satellite = match connect(SATELLITE_PORT) {
            Some(s) => {
                eprintln!("[bridge] connected to satellite (port {})", SATELLITE_PORT);
                s
            }
            None => {
                thread::sleep(Duration::from_secs(1));
                continue;
            }
        };

        run_bridge(ground, satellite);
        eprintln!("[bridge] connection lost, reconnecting...");
        thread::sleep(Duration::from_secs(1));
    }
}
