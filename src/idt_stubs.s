.intel_syntax noprefix
.section .text
.global idt_default_stub
.type idt_default_stub, @function
idt_default_stub:
    cli
    cld
    and rsp, -16
    call idt_unhandled_exception
    ud2
.section .note.GNU-stack,"",@progbits
