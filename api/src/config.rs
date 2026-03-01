//! Read configuration from environment variables.

const DEFAULT_HOST: &str = "127.0.0.1";
const DEFAULT_PORT: u16 = 12345;

pub fn ground_host() -> String {
    std::env::var("GROUND_HOST").unwrap_or_else(|_| DEFAULT_HOST.to_string())
}

pub fn ground_port() -> i32 {
    std::env::var("GROUND_PORT")
        .ok()
        .and_then(|s| s.parse().ok())
        .unwrap_or(DEFAULT_PORT as i32)
}

pub fn server_port() -> u16 {
    std::env::var("PORT")
        .ok()
        .and_then(|s| s.parse().ok())
        .unwrap_or(8080)
}
