#include <idt.h>
#include <common.h>

extern void idt_default_stub(void);
extern void divide_zero_stub(void);
idt_entry_t idt[IDT_SIZE] = {0};
const idt_descriptor_t idt_descriptor = {
    .limit = sizeof(idt) - 1,
    .base = idt,
};

__attribute__((noreturn)) void idt_unhandled_exception(void)
{
    log_error("Unhandled interrupt or exception; halting\n");
    for (;;)
        asm volatile("hlt");
}
__attribute__((noreturn)) void divide_by_zero_exception(uint64_t rip, uint64_t cs)
{
    log_error("Divide by zero exception at RIP %p, CS %p; halting\n", (void *)rip, (void *)cs);
    for (;;)
        asm volatile("hlt");
}
void init_idt(void)
{
    log_info("Initializing IDT at %p\n", idt);
    for (int i = 0; i < IDT_SIZE; i++)
    {
        setup_interrupt_descriptor(i, idt_default_stub, 0x8E, 0);
    }
    setup_interrupt_descriptor(0, divide_zero_stub, 0x8E, 0);
}
void setup_interrupt_descriptor(int idx, void (*handler)(void), uint8_t type_attr, uint8_t ist)
{
    idt[idx].offset_low = (uint16_t)((uintptr_t)handler & 0xFFFF);
    idt[idx].seg_selector = 0x08; // Kernel code segment
    idt[idx].ist = ist & 0x7;
    idt[idx].type_attr = type_attr;
    idt[idx].offset_mid = (uint16_t)(((uintptr_t)handler >> 16) & 0xFFFF);
    idt[idx].offset_high = (uint32_t)(((uintptr_t)handler >> 32) & 0xFFFFFFFF);
    idt[idx].zero = 0;
}
