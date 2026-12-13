ENTRY(_start)
MEMORY
{
    ROM : ORIGIN = 0x08000000, LENGTH = 32M
    IWRAM : ORIGIN = 0x03000000, LENGTH = 32K
}
SECTIONS
{
    .text : {
        *(.text*)
        *(.rodata*)
    } > ROM
    .data : {
        *(.data*)
    } > IWRAM AT > ROM
    .bss : {
        *(.bss*)
        *(COMMON)
    } > IWRAM
}
