#include <idt.h>
#include <common.h>
idt_entry_t idt[IDT_SIZE] = {0};
void init_idt(void)
{
    log_info("Initializing IDT at %p\n", idt);
}
void setup_interrupt_descriptor(int idx, void (*handler)(void), uint8_t type_attr, uint8_t ist)
{
    idt[idx].offset_low = (uint16_t)((uintptr_t)handler & 0xFFFF);
    // idt[idx].seg_selector = 0x08; // Kernel code segment
    idt[idx].ist = ist & 0x7;
    idt[idx].type_attr = type_attr;
    idt[idx].offset_mid = (uint16_t)(((uintptr_t)handler >> 16) & 0xFFFF);
    idt[idx].offset_high = (uint32_t)(((uintptr_t)handler >> 32) & 0xFFFFFFFF);
    idt[idx].zero = 0;
}
