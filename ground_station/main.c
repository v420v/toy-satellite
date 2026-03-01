/*
 * 地上局用STM32: データ中継のみ（責務: MacBook ↔ 衛星間のバイト転送）
 * UART1: MacBook側 (TCP 12345)
 * UART2: 衛星側 (TCP 12346 → bridge → 衛星 Renode 12347)
 */
#include <stdint.h>
#include <stdbool.h>

#define PERIPH_BASE  0x40000000
#define AHB1_OFFSET  0x00020000
#define APB1_OFFSET  0x00000000
#define APB2_OFFSET  0x00010000

#define RCC_BASE        (PERIPH_BASE + AHB1_OFFSET + 0x3800)
#define GPIOA_BASE      (PERIPH_BASE + AHB1_OFFSET + 0x0000)
#define USART1_BASE     (PERIPH_BASE + APB2_OFFSET + 0x1000)
#define USART2_BASE     (PERIPH_BASE + APB1_OFFSET + 0x4400)

#define RCC_AHB1ENR  (*(volatile uint32_t *)(RCC_BASE + 0x30))
#define RCC_APB1ENR  (*(volatile uint32_t *)(RCC_BASE + 0x40))
#define RCC_APB2ENR  (*(volatile uint32_t *)(RCC_BASE + 0x44))

#define GPIOA_MODER  (*(volatile uint32_t *)(GPIOA_BASE + 0x00))
#define GPIOA_AFRL   (*(volatile uint32_t *)(GPIOA_BASE + 0x20))
#define GPIOA_AFRH   (*(volatile uint32_t *)(GPIOA_BASE + 0x24))

#define USART1_SR    (*(volatile uint32_t *)(USART1_BASE + 0x00))
#define USART1_DR    (*(volatile uint32_t *)(USART1_BASE + 0x04))
#define USART1_BRR   (*(volatile uint32_t *)(USART1_BASE + 0x08))
#define USART1_CR1   (*(volatile uint32_t *)(USART1_BASE + 0x0C))

#define USART2_SR    (*(volatile uint32_t *)(USART2_BASE + 0x00))
#define USART2_DR    (*(volatile uint32_t *)(USART2_BASE + 0x04))
#define USART2_BRR   (*(volatile uint32_t *)(USART2_BASE + 0x08))
#define USART2_CR1   (*(volatile uint32_t *)(USART2_BASE + 0x0C))

#define USART_SR_TXE   (1 << 7)
#define USART_SR_RXNE  (1 << 5)

static void uart1_init(void) {
    RCC_AHB1ENR |= (1 << 0);   /* GPIOA */
    RCC_APB2ENR |= (1 << 4);   /* USART1 */

    /* PA9=USART1_TX, PA10=USART1_RX, alternate AF7 */
    GPIOA_MODER &= ~((3 << (2 * 9)) | (3 << (2 * 10)));
    GPIOA_MODER |=  (2 << (2 * 9)) | (2 << (2 * 10));
    GPIOA_AFRH &= ~((0xF << 4) | (0xF << 8));
    GPIOA_AFRH |=  (7 << 4) | (7 << 8);

    USART1_BRR = 0x1117;       /* 9600 baud */
    USART1_CR1 |= (1 << 13);   /* UE */
    USART1_CR1 |= (1 << 3);    /* TE */
    USART1_CR1 |= (1 << 2);    /* RE */
}

static void uart2_init(void) {
    RCC_AHB1ENR |= (1 << 0);   /* GPIOA */
    RCC_APB1ENR |= (1 << 17);  /* USART2 */

    /* PA2=USART2_TX, PA3=USART2_RX, alternate AF7 */
    GPIOA_MODER &= ~((3 << (2 * 2)) | (3 << (2 * 3)));
    GPIOA_MODER |=  (2 << (2 * 2)) | (2 << (2 * 3));
    GPIOA_AFRL &= ~((0xF << 8) | (0xF << 12));
    GPIOA_AFRL |=  (7 << 8) | (7 << 12);

    USART2_BRR = 0x1117;
    USART2_CR1 |= (1 << 13);
    USART2_CR1 |= (1 << 3);
    USART2_CR1 |= (1 << 2);
}

static int uart1_rx_ready(void) {
    return (USART1_SR & USART_SR_RXNE) != 0;
}

static int uart2_rx_ready(void) {
    return (USART2_SR & USART_SR_RXNE) != 0;
}

static void uart1_putc(uint8_t c) {
    while (!(USART1_SR & USART_SR_TXE))
        ;
    USART1_DR = c;
}
static uint8_t uart1_getc(void) {
    while (!(USART1_SR & USART_SR_RXNE))
        ;
    return (uint8_t)(USART1_DR & 0xFF);
}

static void uart2_putc(uint8_t c) {
    while (!(USART2_SR & USART_SR_TXE))
        ;
    USART2_DR = c;
}

static uint8_t uart2_getc(void) {
    while (!(USART2_SR & USART_SR_RXNE))
        ;
    return (uint8_t)(USART2_DR & 0xFF);
}

int main(void) {
    uart1_init();
    uart2_init();

    while (true) {
        if (uart1_rx_ready()) {
            uint8_t c = uart1_getc();
            uart2_putc(c);
        }
        if (uart2_rx_ready()) {
            uint8_t c = uart2_getc();
            uart1_putc(c);
        }
    }
}
