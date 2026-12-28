#ifndef IDT_H
#define IDT_H

#include <stdint.h>
#define IDT_SIZE 256
typedef struct idt_entry
{
    uint16_t offset_low;
    uint16_t seg_selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t zero;
} __attribute__((packed)) idt_entry_t;
extern idt_entry_t idt[IDT_SIZE];
void init_idt(void);
void setup_interrupt_descriptor(int idx, void (*handler)(void), uint8_t type_attr, uint8_t ist);
#endif
