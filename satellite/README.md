# 衛星用STM32F4 (Renode)

衛星用STM32。UART2 を **12347** で公開し、bridge が地上局(12346)と接続する。

## ビルド
```bash
make
```

## Renode 起動手順
```text
emulation CreateServerSocketTerminal 12347 "uart" false
mach create
machine LoadPlatformDescription @platforms/cpus/stm32f4.repl
connector Connect sysbus.usart2 uart
sysbus LoadELF @/Users/ibuki/satcom/satellite/firmware.elf
showAnalyzer sysbus.usart2
start
```
