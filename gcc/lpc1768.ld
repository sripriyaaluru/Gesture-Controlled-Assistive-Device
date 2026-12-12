/*
 * lpc1768.ld - Linker script for the LPC1768 (512 KB flash, 32 KB local RAM).
 * Used only by the GCC build.
 */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 512K
    RAM   (rwx) : ORIGIN = 0x10000000, LENGTH = 32K
}

/* Stack at the top of RAM. The top 32 bytes are left free for the
 * on-chip IAP / ISP routines.                                        */
_estack = ORIGIN(RAM) + LENGTH(RAM) - 32;

ENTRY(Reset_Handler)

SECTIONS
{
    .text :
    {
        KEEP(*(.isr_vector))
        . = 0x2FC;                      /* Code Read Protection word */
        KEEP(*(.crp))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .ARM.exidx :
    {
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    } > FLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    .bss (NOLOAD) :
    {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    end = .;                            /* heap start for newlib (unused) */
    _end = .;
}
