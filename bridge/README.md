地上局 Renode UART2 と衛星 Renode UART2 を TCP で双方向中継するブリッジ。

## ビルド・実行

```bash
cargo build --release
./target/release/ground_bridge
```

- 片方または両方切断時は 1 秒ごとに再接続を試行する。
