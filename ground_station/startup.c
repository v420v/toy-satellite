extern int main(void);

void Reset_Handler(void)
{
    main();
    while(1);
}

__attribute__((section(".isr_vector")))
void (*vector_table[])(void) = {
    (void (*)(void)) 0x20020000,
    Reset_Handler
};
