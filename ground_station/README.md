# 地上局用STM32 (Renode)

役割: **データの受け渡しのみ**（TC/TMの生成・解析は行わない）。

- **UART1 (usart1)**: MacBook CLI 接続用 → TCP 12345
- **UART2 (usart2)**: 衛星側との接続用 → TCP 12346（bridge がここに接続し、衛星 Renode 12347 へ中継）

## ビルド

```bash
make
```

## Renode 起動手順

```text
emulation CreateServerSocketTerminal 12345 "uart1" false
emulation CreateServerSocketTerminal 12346 "uart2" false
mach create
machine LoadPlatformDescription @platforms/cpus/stm32f4.repl
connector Connect sysbus.usart1 uart1
connector Connect sysbus.usart2 uart2
sysbus LoadELF @YOUR_PATH_TO_/ground_station/firmware.elf
start
```
