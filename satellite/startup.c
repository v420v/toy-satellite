#include <stdint.h>

extern int main(void);
void SysTick_Handler(void);

#define SCB_VTOR  (*(volatile uint32_t *)0xE000ED08)
#define VTOR_FLASH 0x08000000

static void default_handler(void) { for(;;); }

void Reset_Handler(void)
{
    SCB_VTOR = VTOR_FLASH; /* ベクタテーブルを Flash 先頭に */
    main();
    while(1);
}

__attribute__((section(".isr_vector")))
void (*vector_table[])(void) = {
    (void (*)(void)) 0x20020000,
    Reset_Handler,
    default_handler, /* NMI */
    default_handler, /* HardFault */
    default_handler, /* MemManage */
    default_handler, /* BusFault */
    default_handler, /* UsageFault */
    0, 0, 0, 0,     /* Reserved */
    default_handler, /* SVC */
    default_handler, /* DebugMon */
    0,               /* Reserved */
    default_handler, /* PendSV */
    SysTick_Handler  /* SysTick */
};
