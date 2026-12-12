/*
 * LPC17xx.h - MINIMAL register definitions for the GCC build only.
 *
 * Keil uVision does NOT use this file: it uses the official CMSIS
 * LPC17xx.h from the LPC1700 device pack. This file only contains the
 * registers this project needs, with the same names as the official
 * header, so the source files compile unchanged with either one.
 *
 * Addresses and offsets are from the LPC176x/5x User Manual (UM10360).
 */
#ifndef LPC17XX_MIN_H
#define LPC17XX_MIN_H

#include <stdint.h>

#define __I   volatile const
#define __O   volatile
#define __IO  volatile

/* ------------------------------------------------------------------ */
/* Interrupt numbers (only those used)                                 */
/* ------------------------------------------------------------------ */
typedef enum IRQn {
    TIMER0_IRQn = 1,
    TIMER1_IRQn = 2,
    I2C1_IRQn   = 11,
    EINT2_IRQn  = 20
} IRQn_Type;

/* ------------------------------------------------------------------ */
/* System control (0x400F C000)                                        */
/* ------------------------------------------------------------------ */
typedef struct {
    __IO uint32_t FLASHCFG;         /* 0x000 */
         uint32_t RESERVED0[31];
    __IO uint32_t PLL0CON;          /* 0x080 */
    __IO uint32_t PLL0CFG;          /* 0x084 */
    __I  uint32_t PLL0STAT;         /* 0x088 */
    __O  uint32_t PLL0FEED;         /* 0x08C */
         uint32_t RESERVED1[4];
    __IO uint32_t PLL1CON;          /* 0x0A0 */
    __IO uint32_t PLL1CFG;          /* 0x0A4 */
    __I  uint32_t PLL1STAT;         /* 0x0A8 */
    __O  uint32_t PLL1FEED;         /* 0x0AC */
         uint32_t RESERVED2[4];
    __IO uint32_t PCON;             /* 0x0C0 */
    __IO uint32_t PCONP;            /* 0x0C4 */
         uint32_t RESERVED3[15];
    __IO uint32_t CCLKCFG;          /* 0x104 */
    __IO uint32_t USBCLKCFG;        /* 0x108 */
    __IO uint32_t CLKSRCSEL;        /* 0x10C */
         uint32_t RESERVED4[12];
    __IO uint32_t EXTINT;           /* 0x140 */
         uint32_t RESERVED5;
    __IO uint32_t EXTMODE;          /* 0x148 */
    __IO uint32_t EXTPOLAR;         /* 0x14C */
         uint32_t RESERVED6[12];
    __IO uint32_t RSID;             /* 0x180 */
         uint32_t RESERVED7[7];
    __IO uint32_t SCS;              /* 0x1A0 */
    __IO uint32_t IRCTRIM;          /* 0x1A4 */
    __IO uint32_t PCLKSEL0;         /* 0x1A8 */
    __IO uint32_t PCLKSEL1;         /* 0x1AC */
} LPC_SC_TypeDef;

/* ------------------------------------------------------------------ */
/* Pin connect block (0x4002 C000)                                     */
/* ------------------------------------------------------------------ */
typedef struct {
    __IO uint32_t PINSEL0;          /* 0x00 */
    __IO uint32_t PINSEL1;
    __IO uint32_t PINSEL2;
    __IO uint32_t PINSEL3;
    __IO uint32_t PINSEL4;          /* 0x10 */
    __IO uint32_t PINSEL5;
    __IO uint32_t PINSEL6;
    __IO uint32_t PINSEL7;
    __IO uint32_t PINSEL8;
    __IO uint32_t PINSEL9;
    __IO uint32_t PINSEL10;         /* 0x28 */
         uint32_t RESERVED0[5];
    __IO uint32_t PINMODE0;         /* 0x40 */
    __IO uint32_t PINMODE1;
    __IO uint32_t PINMODE2;
    __IO uint32_t PINMODE3;
    __IO uint32_t PINMODE4;         /* 0x50 */
    __IO uint32_t PINMODE5;
    __IO uint32_t PINMODE6;
    __IO uint32_t PINMODE7;
    __IO uint32_t PINMODE8;
    __IO uint32_t PINMODE9;         /* 0x64 */
    __IO uint32_t PINMODE_OD0;      /* 0x68 */
    __IO uint32_t PINMODE_OD1;
    __IO uint32_t PINMODE_OD2;
    __IO uint32_t PINMODE_OD3;
    __IO uint32_t PINMODE_OD4;      /* 0x78 */
    __IO uint32_t I2CPADCFG;        /* 0x7C */
} LPC_PINCON_TypeDef;

/* ------------------------------------------------------------------ */
/* Fast GPIO (0x2009 C000 + 0x20 * port)                               */
/* ------------------------------------------------------------------ */
typedef struct {
    __IO uint32_t FIODIR;           /* 0x00 */
         uint32_t RESERVED0[3];
    __IO uint32_t FIOMASK;          /* 0x10 */
    __IO uint32_t FIOPIN;           /* 0x14 */
    __IO uint32_t FIOSET;           /* 0x18 */
    __O  uint32_t FIOCLR;           /* 0x1C */
} LPC_GPIO_TypeDef;

/* ------------------------------------------------------------------ */
/* Timers 0..3                                                         */
/* ------------------------------------------------------------------ */
typedef struct {
    __IO uint32_t IR;               /* 0x00 */
    __IO uint32_t TCR;              /* 0x04 */
    __IO uint32_t TC;               /* 0x08 */
    __IO uint32_t PR;               /* 0x0C */
    __IO uint32_t PC;               /* 0x10 */
    __IO uint32_t MCR;              /* 0x14 */
    __IO uint32_t MR0;              /* 0x18 */
    __IO uint32_t MR1;
    __IO uint32_t MR2;
    __IO uint32_t MR3;
    __IO uint32_t CCR;              /* 0x28 */
    __I  uint32_t CR0;
    __I  uint32_t CR1;
         uint32_t RESERVED0[2];
    __IO uint32_t EMR;              /* 0x3C */
         uint32_t RESERVED1[12];
    __IO uint32_t CTCR;             /* 0x70 */
} LPC_TIM_TypeDef;

/* ------------------------------------------------------------------ */
/* I2C 0..2                                                            */
/* ------------------------------------------------------------------ */
typedef struct {
    __IO uint32_t I2CONSET;         /* 0x00 */
    __I  uint32_t I2STAT;           /* 0x04 */
    __IO uint32_t I2DAT;            /* 0x08 */
    __IO uint32_t I2ADR0;           /* 0x0C */
    __IO uint32_t I2SCLH;           /* 0x10 */
    __IO uint32_t I2SCLL;           /* 0x14 */
    __O  uint32_t I2CONCLR;         /* 0x18 */
    __IO uint32_t MMCTRL;           /* 0x1C */
} LPC_I2C_TypeDef;

/* ------------------------------------------------------------------ */
/* Peripheral instances                                                */
/* ------------------------------------------------------------------ */
#define LPC_SC      ((LPC_SC_TypeDef     *) 0x400FC000UL)
#define LPC_PINCON  ((LPC_PINCON_TypeDef *) 0x4002C000UL)
#define LPC_GPIO0   ((LPC_GPIO_TypeDef   *) 0x2009C000UL)
#define LPC_GPIO1   ((LPC_GPIO_TypeDef   *) 0x2009C020UL)
#define LPC_GPIO2   ((LPC_GPIO_TypeDef   *) 0x2009C040UL)
#define LPC_TIM0    ((LPC_TIM_TypeDef    *) 0x40004000UL)
#define LPC_TIM1    ((LPC_TIM_TypeDef    *) 0x40008000UL)
#define LPC_I2C1    ((LPC_I2C_TypeDef    *) 0x4005C000UL)

/* ------------------------------------------------------------------ */
/* Cortex-M3 core helpers (subset of CMSIS core_cm3.h)                 */
/* ------------------------------------------------------------------ */
#define NVIC_PRIO_BITS  5u           /* LPC17xx implements 5 priority bits */
#define NVIC_ISER       ((volatile uint32_t *) 0xE000E100UL)
#define NVIC_ICER       ((volatile uint32_t *) 0xE000E180UL)
#define NVIC_IPR        ((volatile uint8_t  *) 0xE000E400UL)

static __inline void NVIC_EnableIRQ(IRQn_Type irq)
{
    NVIC_ISER[(uint32_t)irq >> 5] = 1UL << ((uint32_t)irq & 31UL);
}

static __inline void NVIC_DisableIRQ(IRQn_Type irq)
{
    NVIC_ICER[(uint32_t)irq >> 5] = 1UL << ((uint32_t)irq & 31UL);
}

static __inline void NVIC_SetPriority(IRQn_Type irq, uint32_t priority)
{
    NVIC_IPR[(uint32_t)irq] = (uint8_t)((priority << (8u - NVIC_PRIO_BITS)) & 0xFFu);
}

static __inline void __enable_irq(void)  { __asm volatile ("cpsie i" : : : "memory"); }
static __inline void __disable_irq(void) { __asm volatile ("cpsid i" : : : "memory"); }
static __inline void __WFI(void)         { __asm volatile ("wfi"); }

/* ------------------------------------------------------------------ */
/* System clock (gcc/system_lpc1768.c)                                 */
/* ------------------------------------------------------------------ */
extern uint32_t SystemCoreClock;
void SystemInit(void);
void SystemCoreClockUpdate(void);

#endif /* LPC17XX_MIN_H */
