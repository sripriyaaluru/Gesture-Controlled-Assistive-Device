/*
 * system_lpc1768.c - Clock set-up for the GCC build (Keil supplies its own
 * system_LPC17xx.c with the same result).
 *
 * 12 MHz crystal -> PLL0 (M = 100, N = 6) -> FCCO = 400 MHz
 * CCLK = 400 / 4 = 100 MHz, all peripheral clocks = CCLK / 4 = 25 MHz.
 * Sequence from UM10360 section 4.5.13.
 */
#include <LPC17xx.h>

#define XTAL_HZ         12000000UL
#define IRC_HZ          4000000UL
#define RTC_HZ          32768UL

#define PLL0_M          100UL
#define PLL0_N          6UL
#define CCLK_DIV        4UL

#define PLLE0_STAT      (1UL << 24)
#define PLLC0_STAT      (1UL << 25)
#define PLOCK0          (1UL << 26)

uint32_t SystemCoreClock = IRC_HZ;      /* value after reset */

static void pll0_feed(void)
{
    LPC_SC->PLL0FEED = 0xAA;
    LPC_SC->PLL0FEED = 0x55;
}

void SystemInit(void)
{
    /* Flash accelerator: 5 CPU clocks per flash access (up to 100 MHz). */
    LPC_SC->FLASHCFG = (LPC_SC->FLASHCFG & ~0x0000F000UL) | (4UL << 12);

    /* Start the main oscillator (1 - 20 MHz range) and wait until stable. */
    LPC_SC->SCS = (1UL << 5);
    while ((LPC_SC->SCS & (1UL << 6)) == 0UL) { }

    /* 1-2. Disconnect and disable PLL0 in case the boot loader left it on. */
    if (LPC_SC->PLL0STAT & PLLC0_STAT) {
        LPC_SC->PLL0CON = 1UL;  pll0_feed();
    }
    LPC_SC->PLL0CON = 0UL;      pll0_feed();

    /* Peripheral clocks must be chosen before PLL0 is enabled (errata). */
    LPC_SC->PCLKSEL0 = 0UL;     /* all CCLK / 4 */
    LPC_SC->PCLKSEL1 = 0UL;

    /* 3-4. CPU divider and clock source (main oscillator). */
    LPC_SC->CCLKCFG   = CCLK_DIV - 1UL;
    LPC_SC->CLKSRCSEL = 1UL;

    /* 5-6. Configure and enable PLL0. */
    LPC_SC->PLL0CFG = ((PLL0_N - 1UL) << 16) | (PLL0_M - 1UL);
    pll0_feed();
    LPC_SC->PLL0CON = 1UL;
    pll0_feed();

    /* 8. Wait for lock, 9. connect. */
    while ((LPC_SC->PLL0STAT & PLOCK0) == 0UL) { }
    LPC_SC->PLL0CON = 3UL;
    pll0_feed();
    while ((LPC_SC->PLL0STAT & (PLLE0_STAT | PLLC0_STAT)) != (PLLE0_STAT | PLLC0_STAT)) { }

    SystemCoreClockUpdate();
}

void SystemCoreClockUpdate(void)
{
    uint32_t src, stat, m, n;

    switch (LPC_SC->CLKSRCSEL & 3UL) {
    case 1UL: src = XTAL_HZ; break;
    case 2UL: src = RTC_HZ;  break;
    default:  src = IRC_HZ;  break;
    }

    stat = LPC_SC->PLL0STAT;
    if ((stat & (PLLE0_STAT | PLLC0_STAT)) == (PLLE0_STAT | PLLC0_STAT)) {
        m = (stat & 0x7FFFUL) + 1UL;
        n = ((stat >> 16) & 0xFFUL) + 1UL;
        SystemCoreClock = (uint32_t)((2ULL * m * src / n) / ((LPC_SC->CCLKCFG & 0xFFUL) + 1UL));
    } else {
        SystemCoreClock = src / ((LPC_SC->CCLKCFG & 0xFFUL) + 1UL);
    }
}
