地上局 TCP へ TC 送信・TM 受信する REST API。

## ビルド・実行

- Rust 1.70+
- C コンパイラ（clang / gcc）
- `core/ccsds.h`（同一リポジトリ）

```bash
# リポジトリルートから
cd api_rust
cargo build --release
./target/release/satcom-api
```

- デフォルト: `:8080` で待ち受け。環境変数 `PORT`, `GROUND_HOST`, `GROUND_PORT` で変更可。

## エンドポイント

- **GET /api/hk** … 衛星 HK 取得。
- **GET /health** … APIヘルスチェック。
