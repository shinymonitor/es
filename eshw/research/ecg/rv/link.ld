/* link.ld  64 KiB of RAM at 0: code and constants, data, bss, then the stack at the top */

MEMORY { RAM (rwx) : ORIGIN = 0, LENGTH = 64K }

ENTRY(_start)

SECTIONS {
    .text : {
        *(.text.start)
        *(.text .text.*)
    } > RAM
    .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } > RAM
    .data : { *(.data .data.* .sdata .sdata.*) } > RAM
    .bss : {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
    /DISCARD/ : { *(.comment) *(.riscv.attributes) *(.note*) }
}
