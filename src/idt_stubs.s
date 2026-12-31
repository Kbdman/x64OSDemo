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

.global divide_zero_stub
.type divide_zero_stub, @function
divide_zero_stub:
    cld
    push rdi
    push rsi
    mov rdi,[rsp+16]
    mov rsi,[rsp+24]
    sub rsp,8
    call divide_by_zero_exception
    add rsp,8
    pop rsi
    pop rdi
    iretq
.section .note.GNU-stack,"",@progbits
