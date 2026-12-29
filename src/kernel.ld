ENTRY(_start)

SECTIONS
{
    . = 0x0100000;
    .text.start : { 
        *(.text.start) 
        }
    . = 0x0101000;
    .text : { *(.text) }
    .rodata : { *(.rodata*) }
    .eh_frame : { *(.eh_frame*) }
    .note.gnu.build-id : { *(.note.gnu.build-id) }
    . = MAX(0x0104000, ALIGN(0x1000));
    .data : {
        *(.data .data.*)
        *(.bss .bss.*)
        *(COMMON)
}
}
