/*
 * startup_lpc1768.c - Vector table and reset code for the GCC build,
 * written in C (Keil supplies its own startup_LPC17xx.s instead).
 *
 * Reset_Handler copies initialised data from flash to RAM, clears .bss,
 * sets up the clock with SystemInit() and calls main().
 */
#include <stdint.h>

extern uint32_t _estack;        /* symbols from lpc1768.ld */
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;

extern int  main(void);
extern void SystemInit(void);

void Reset_Handler(void);
void Default_Handler(void);

#define WEAK_DEFAULT __attribute__((weak, alias("Default_Handler")))

/* Cortex-M3 exceptions */
void NMI_Handler(void)            WEAK_DEFAULT;
void HardFault_Handler(void)      WEAK_DEFAULT;
void MemManage_Handler(void)      WEAK_DEFAULT;
void BusFault_Handler(void)       WEAK_DEFAULT;
void UsageFault_Handler(void)     WEAK_DEFAULT;
void SVC_Handler(void)            WEAK_DEFAULT;
void DebugMon_Handler(void)       WEAK_DEFAULT;
void PendSV_Handler(void)         WEAK_DEFAULT;
void SysTick_Handler(void)        WEAK_DEFAULT;

/* LPC17xx peripheral interrupts (names match Keil's startup file) */
void WDT_IRQHandler(void)         WEAK_DEFAULT;
void TIMER0_IRQHandler(void)      WEAK_DEFAULT;
void TIMER1_IRQHandler(void)      WEAK_DEFAULT;
void TIMER2_IRQHandler(void)      WEAK_DEFAULT;
void TIMER3_IRQHandler(void)      WEAK_DEFAULT;
void UART0_IRQHandler(void)       WEAK_DEFAULT;
void UART1_IRQHandler(void)       WEAK_DEFAULT;
void UART2_IRQHandler(void)       WEAK_DEFAULT;
void UART3_IRQHandler(void)       WEAK_DEFAULT;
void PWM1_IRQHandler(void)        WEAK_DEFAULT;
void I2C0_IRQHandler(void)        WEAK_DEFAULT;
void I2C1_IRQHandler(void)        WEAK_DEFAULT;
void I2C2_IRQHandler(void)        WEAK_DEFAULT;
void SPI_IRQHandler(void)         WEAK_DEFAULT;
void SSP0_IRQHandler(void)        WEAK_DEFAULT;
void SSP1_IRQHandler(void)        WEAK_DEFAULT;
void PLL0_IRQHandler(void)        WEAK_DEFAULT;
void RTC_IRQHandler(void)         WEAK_DEFAULT;
void EINT0_IRQHandler(void)       WEAK_DEFAULT;
void EINT1_IRQHandler(void)       WEAK_DEFAULT;
void EINT2_IRQHandler(void)       WEAK_DEFAULT;
void EINT3_IRQHandler(void)       WEAK_DEFAULT;
void ADC_IRQHandler(void)         WEAK_DEFAULT;
void BOD_IRQHandler(void)         WEAK_DEFAULT;
void USB_IRQHandler(void)         WEAK_DEFAULT;
void CAN_IRQHandler(void)         WEAK_DEFAULT;
void DMA_IRQHandler(void)         WEAK_DEFAULT;
void I2S_IRQHandler(void)         WEAK_DEFAULT;
void ENET_IRQHandler(void)        WEAK_DEFAULT;
void RIT_IRQHandler(void)         WEAK_DEFAULT;
void MCPWM_IRQHandler(void)       WEAK_DEFAULT;
void QEI_IRQHandler(void)         WEAK_DEFAULT;
void PLL1_IRQHandler(void)        WEAK_DEFAULT;
void USBActivity_IRQHandler(void) WEAK_DEFAULT;
void CANActivity_IRQHandler(void) WEAK_DEFAULT;

typedef void (*vector_t)(void);

/* Entry 7 is the boot checksum; Flash Magic / lpc21isp fill it in. */
__attribute__((section(".isr_vector"), used))
const vector_t g_vectors[16 + 35] = {
    (vector_t)&_estack,
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    0, 0, 0, 0,
    SVC_Handler,
    DebugMon_Handler,
    0,
    PendSV_Handler,
    SysTick_Handler,

    WDT_IRQHandler,         /* 0  */
    TIMER0_IRQHandler,      /* 1  */
    TIMER1_IRQHandler,      /* 2  */
    TIMER2_IRQHandler,      /* 3  */
    TIMER3_IRQHandler,      /* 4  */
    UART0_IRQHandler,       /* 5  */
    UART1_IRQHandler,       /* 6  */
    UART2_IRQHandler,       /* 7  */
    UART3_IRQHandler,       /* 8  */
    PWM1_IRQHandler,        /* 9  */
    I2C0_IRQHandler,        /* 10 */
    I2C1_IRQHandler,        /* 11 */
    I2C2_IRQHandler,        /* 12 */
    SPI_IRQHandler,         /* 13 */
    SSP0_IRQHandler,        /* 14 */
    SSP1_IRQHandler,        /* 15 */
    PLL0_IRQHandler,        /* 16 */
    RTC_IRQHandler,         /* 17 */
    EINT0_IRQHandler,       /* 18 */
    EINT1_IRQHandler,       /* 19 */
    EINT2_IRQHandler,       /* 20 */
    EINT3_IRQHandler,       /* 21 */
    ADC_IRQHandler,         /* 22 */
    BOD_IRQHandler,         /* 23 */
    USB_IRQHandler,         /* 24 */
    CAN_IRQHandler,         /* 25 */
    DMA_IRQHandler,         /* 26 */
    I2S_IRQHandler,         /* 27 */
    ENET_IRQHandler,        /* 28 */
    RIT_IRQHandler,         /* 29 */
    MCPWM_IRQHandler,       /* 30 */
    QEI_IRQHandler,         /* 31 */
    PLL1_IRQHandler,        /* 32 */
    USBActivity_IRQHandler, /* 33 */
    CANActivity_IRQHandler  /* 34 */
};

/* Code Read Protection word at 0x2FC. 0xFFFFFFFF = no protection.
 * Never put 0x12345678, 0x87654321, 0x43218765 or 0x4E697370 here: those
 * values lock the chip against ISP / JTAG.                             */
__attribute__((section(".crp"), used))
const uint32_t g_crp_word = 0xFFFFFFFFUL;

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    while (dst < &_edata) {
        *dst++ = *src++;
    }
    for (dst = &_sbss; dst < &_ebss; ) {
        *dst++ = 0UL;
    }

    SystemInit();
    (void)main();

    for (;;) { }
}

void Default_Handler(void)
{
    for (;;) { }    /* unexpected interrupt: stop here (visible in a debugger) */
}
