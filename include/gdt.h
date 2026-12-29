#ifndef GDT_H
#define GDT_H
#include <stdint.h>

typedef struct seg_descriptor
{
    uint64_t info;
} __attribute__((packed)) seg_descriptor_t;

/**
 * Set the descriptor's split 32-bit base field.
 * @param seg Descriptor to update; must point to a valid 8-byte descriptor.
 * @param base 32-bit base value to encode across bits 16-39 and 56-63.
 */
void seg_descriptor_set_base(seg_descriptor_t *seg, uint32_t base);
/**
 * Read the descriptor's split 32-bit base field.
 * @param seg Descriptor to read; must point to a valid 8-byte descriptor.
 * @return The decoded 32-bit base value.
 */
uint32_t seg_descriptor_get_base(seg_descriptor_t *seg);

/**
 * Set the descriptor's raw 20-bit limit field.
 * @param seg Descriptor to update; must point to a valid 8-byte descriptor.
 * @param limit Raw encoded limit (0..0xFFFFF). Larger values are logged and ignored.
 *              The G flag determines whether the effective limit is byte- or page-granular.
 */
void seg_descriptor_set_limit(seg_descriptor_t *seg, uint32_t limit);
/**
 * Read the descriptor's raw 20-bit limit field.
 * @param seg Descriptor to read; must point to a valid 8-byte descriptor.
 * @return The encoded field, not the granularity-adjusted effective limit.
 */
uint32_t seg_descriptor_get_limit(seg_descriptor_t *seg);

/**
 * Set the 4-bit type field.
 * @param seg Descriptor to update; must point to a valid 8-byte descriptor.
 * @param type Type value; only the lowest 4 bits are stored.
 */
void seg_descriptor_set_type(seg_descriptor_t *seg, unsigned char type);
/**
 * Set the granularity (G) flag.
 * @param seg Descriptor to update; must point to a valid 8-byte descriptor.
 * @param gran Flag value; only the lowest bit is stored (0=byte, 1=4 KiB units).
 */
void seg_descriptor_set_granularity(seg_descriptor_t *seg, unsigned char gran);
/**
 * Set the present (P) flag.
 * @param seg Descriptor to update; must point to a valid 8-byte descriptor.
 * @param present Flag value; only the lowest bit is stored (0=not present, 1=present).
 */
void seg_descriptor_set_present(seg_descriptor_t *seg, unsigned char present);
/**
 * Set the 2-bit descriptor privilege level (DPL).
 * @param seg Descriptor to update; must point to a valid 8-byte descriptor.
 * @param dpl Privilege level; only the lowest 2 bits are stored (0..3).
 */
void seg_descriptor_set_dpl(seg_descriptor_t *seg, unsigned char dpl);
/**
 * Set the descriptor class (S) flag.
 * @param seg Descriptor to update; must point to a valid 8-byte descriptor.
 * @param flag Flag value; only the lowest bit is stored (1=code/data, 0=system).
 */
void seg_descriptor_set_s_flag(seg_descriptor_t *seg, unsigned char flag);

/* Read the current GDTR into the implementation's internal state. */
void get_gdt(void);
/* Print the current GDT entries to the kernel log. */
void show_gdt(void);
/* Load the kernel GDT and reload segments; leaves maskable interrupts disabled.
 * The IDT transition and exception/NMI handling are not yet implemented. */
void init_gdt(void);
#endif // GDT_H
