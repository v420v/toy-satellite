CC=arm-none-eabi-gcc
CFLAGS=-mcpu=cortex-m4 -mthumb -nostdlib -Wall
LDFLAGS=-T linker.ld

all:
	$(CC) $(CFLAGS) startup.c main.c $(LDFLAGS) -o firmware.elf

clean:
	rm -f firmware.elf
