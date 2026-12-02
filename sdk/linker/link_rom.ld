/* ROM-resident SD loader.
 * Text lives in the 32 KiB mask ROM at the reset vector.
 * Small .data/.bss live in uncached SRAM above the image staging buffer.
 * The staging buffer is 0x20020000 .. 0x2003C200 and is not a linker section.
 */
OUTPUT_ARCH("riscv")
ENTRY(_start)

MEMORY
{
    ROM (rx) : ORIGIN = 0x00010000, LENGTH = 32K
    RAM (rw) : ORIGIN = 0x2003E000, LENGTH = 2K
}

__stack_top = 0x20040000;

SECTIONS
{
    .text : ALIGN(4)
    {
        KEEP(*(.text.init))
        *(.text .text.*)
        *(.rodata .rodata.* .srodata .srodata.*)
        . = ALIGN(4);
    } > ROM

    .data : ALIGN(4)
    {
        __data_start = .;
        *(.data .data.* .sdata .sdata.*)
        . = ALIGN(4);
        __data_end = .;
    } > RAM AT > ROM
    __data_lma = LOADADDR(.data);

    .init_array : ALIGN(4)
    {
        __init_array_start = .;
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) .init_array))
        __init_array_end = .;
    } > ROM

    .bss (NOLOAD) : ALIGN(4)
    {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM

    ASSERT(__bss_end <= 0x2003E800, "loader bss collides with its stack")
    ASSERT(__data_end <= 0x2003E800, "loader data exceeds its RAM window")

    /DISCARD/ : { *(.comment) *(.riscv.attributes) *(.note*) *(.eh_frame*) }
}
