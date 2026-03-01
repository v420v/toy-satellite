// 既存の C プログラム (api/client/ground_client.c) をコンパイルし、
// Rust から FFI で GroundGetHK を呼び出すためにリンクする。
fn main() {
    let api_client = std::path::Path::new("..").join("api").join("client");
    let core = std::path::Path::new("..").join("core");
    let ground_c = api_client.join("ground_client.c");

    if !ground_c.exists() {
        panic!(
            "C source not found: {} (run from repo root or api_rust/)",
            ground_c.display()
        );
    }

    cc::Build::new()
        .file(ground_c)
        .include(&api_client)
        .include(&core)
        .compile("ground_client");
}
