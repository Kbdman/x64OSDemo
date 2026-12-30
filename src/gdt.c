#include <common.h>
#include <gdt.h>
#include <idt.h>
#include <stddef.h>

static const uint64_t SEGMENT_BASE_MASK =
    (UINT64_C(0xFFFF) << 16) | (UINT64_C(0xFF) << 32) |
    (UINT64_C(0xFF) << 56);
static const uint64_t SEGMENT_LIMIT_MASK =
    UINT64_C(0xFFFF) | (UINT64_C(0xF) << 48);

static unsigned char get_type(seg_descriptor_t *seg)
{
    return (seg->info >> 40) & 0xF;
}
typedef struct __attribute__((packed))
{
    unsigned short limit;
    seg_descriptor_t *base;
} gdt_descriptor_table;

gdt_descriptor_table gdt;
void get_gdt()
{
    asm volatile("sgdt %0" : "=m"(gdt));
}
void set_gdt()
{
    asm volatile(
        "cli\n\t"
        "lgdt %0\n\t"
        "lidt %1\n\t"
        "pushq $0x08\n\t"
        /* 1f refers to the next "1:" label, where lretq resumes with the new CS. */
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "1:\n\t"
        "movw $0x10, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%ss\n\t"
        /* TODO: Enable interrupts only after configuring the interrupt controller
         * and installing IRQ handlers; the current fallback handler halts. */
        /* "sti\n\t" */
        :
        : "m"(gdt), "m"(idt_descriptor)
        : "rax", "memory");
}
void show_gdt()
{
    get_gdt();
    log_info("GDT Base: %p\tGDT Limit: %x\n",
             (void *)gdt.base, (unsigned int)gdt.limit);
    size_t last_entry = gdt.limit / sizeof(seg_descriptor_t);
    for (size_t i = 0; i <= last_entry; i++)
    {
        seg_descriptor_t *seg = &gdt.base[i];
        uint32_t base = seg_descriptor_get_base(seg);
        log_info("Segment Base: %08x\tLimit: %05x\tType: %x\n",
                 base, seg_descriptor_get_limit(seg),
                 (unsigned int)get_type(seg));
    }
}
seg_descriptor_t my_gdt[4] = {0};
void seg_descriptor_set_base(seg_descriptor_t *seg, uint32_t base)
{
    seg->info &= ~SEGMENT_BASE_MASK;
    seg->info |= ((uint64_t)(base & UINT32_C(0xFFFF)) << 16) |
                 ((uint64_t)((base >> 16) & UINT32_C(0xFF)) << 32) |
                 ((uint64_t)((base >> 24) & UINT32_C(0xFF)) << 56);
}
uint32_t seg_descriptor_get_base(seg_descriptor_t *seg)
{
    return (uint32_t)((seg->info >> 16) & UINT64_C(0xFFFF)) |
           (uint32_t)(((seg->info >> 32) & UINT64_C(0xFF)) << 16) |
           (uint32_t)(((seg->info >> 56) & UINT64_C(0xFF)) << 24);
}
void seg_descriptor_set_limit(seg_descriptor_t *seg, uint32_t limit)
{
    if (limit > UINT32_C(0xFFFFF))
    {
        log_error("GDT segment limit exceeds 20-bit field\n");
        return;
    }
    seg->info &= ~SEGMENT_LIMIT_MASK;
    seg->info |= (uint64_t)(limit & UINT32_C(0xFFFF)) |
                 ((uint64_t)((limit >> 16) & UINT32_C(0xF)) << 48);
}
uint32_t seg_descriptor_get_limit(seg_descriptor_t *seg)
{
    return (uint32_t)(seg->info & UINT64_C(0xFFFF)) |
           (uint32_t)(((seg->info >> 48) & UINT64_C(0xF)) << 16);
}
void seg_descriptor_set_type(seg_descriptor_t *seg, unsigned char type)
{
    seg->info &= ~(UINT64_C(0xF) << 40);
    seg->info |= ((uint64_t)(type & 0xF) << 40);
}
void seg_descriptor_set_granularity(seg_descriptor_t *seg, unsigned char gran)
{
    seg->info &= ~(UINT64_C(0x1) << 55);
    seg->info |= ((uint64_t)(gran & 0x1) << 55);
}
void seg_descriptor_set_present(seg_descriptor_t *seg, unsigned char present)
{
    seg->info &= ~(UINT64_C(0x1) << 47);
    seg->info |= ((uint64_t)(present & 0x1) << 47);
}
void seg_descriptor_set_dpl(seg_descriptor_t *seg, unsigned char dpl)
{
    seg->info &= ~(UINT64_C(0x3) << 45);
    seg->info |= ((uint64_t)(dpl & 0x3) << 45);
}
void seg_descriptor_set_s_flag(seg_descriptor_t *seg, unsigned char flag)
{
    seg->info &= ~(UINT64_C(0x1) << 44);
    seg->info |= ((uint64_t)(flag & 0x1) << 44);
}
void seg_descriptor_set_avl(seg_descriptor_t *seg, unsigned char avl)
{
    seg->info &= ~(UINT64_C(0x1) << 52);
    seg->info |= ((uint64_t)(avl & 0x1) << 52);
}
void seg_descriptor_set_l_flag(seg_descriptor_t *seg, unsigned char l)
{
    seg->info &= ~(UINT64_C(0x1) << 53);
    seg->info |= ((uint64_t)(l & 0x1) << 53);
}
void seg_descriptor_set_DB_flag(seg_descriptor_t *seg, unsigned char db)
{
    seg->info &= ~(UINT64_C(0x1) << 54);
    seg->info |= ((uint64_t)(db & 0x1) << 54);
}
// refer to https://wiki.osdev.org/GDT_Tutorial#Flat_Setup
seg_descriptor_t new_gdt[6] = {0};

void init_gdt()
{
    log_info("Initializing GDT\n");
    // first descriptor is null descriptor
    // in 64bit mode ,the base and limit of segment descriptor are ignored

    // here create a simple gdt refered from https://wiki.osdev.org/GDT_Tutorial#Flat_Setup
    // second descriptor is code segment for kernel (ring 0)
    seg_descriptor_set_type(&new_gdt[1], 0xA);      // Code segment
    seg_descriptor_set_s_flag(&new_gdt[1], 1);      // Code/data segment
    seg_descriptor_set_present(&new_gdt[1], 1);     // Present
    seg_descriptor_set_dpl(&new_gdt[1], 0);         // Ring 0
    seg_descriptor_set_granularity(&new_gdt[1], 1); // 4 KiB units
    seg_descriptor_set_DB_flag(&new_gdt[1], 0);     // DB flag
    seg_descriptor_set_l_flag(&new_gdt[1], 1);      // L flag
    seg_descriptor_set_avl(&new_gdt[1], 0);         // AVL flag

    // third descriptor is data segment for kernel (ring 0)
    seg_descriptor_set_type(&new_gdt[2], 0x2);      // Data segment
    seg_descriptor_set_s_flag(&new_gdt[2], 1);      // Code/data segment
    seg_descriptor_set_present(&new_gdt[2], 1);     // Present
    seg_descriptor_set_dpl(&new_gdt[2], 0);         // Ring 0
    seg_descriptor_set_granularity(&new_gdt[2], 1); // 4 KiB units
    seg_descriptor_set_DB_flag(&new_gdt[2], 1);     // DB flag
    seg_descriptor_set_l_flag(&new_gdt[2], 0);      // L flag
    seg_descriptor_set_avl(&new_gdt[2], 0);         // AVL flag

    // fourth descriptor is code segment for user (ring 3)
    seg_descriptor_set_type(&new_gdt[3], 0xA);      // Code segment
    seg_descriptor_set_s_flag(&new_gdt[3], 1);      // Code/data segment
    seg_descriptor_set_present(&new_gdt[3], 1);     // Present
    seg_descriptor_set_dpl(&new_gdt[3], 3);         // Ring 3
    seg_descriptor_set_granularity(&new_gdt[3], 1); // 4 KiB units
    seg_descriptor_set_DB_flag(&new_gdt[3], 0);     // DB flag
    seg_descriptor_set_l_flag(&new_gdt[3], 1);      // L flag
    seg_descriptor_set_avl(&new_gdt[3], 0);         // AVL flag

    // fifth descriptor is data segment for user (ring 3)
    seg_descriptor_set_type(&new_gdt[4], 0x2);      // Data segment
    seg_descriptor_set_s_flag(&new_gdt[4], 1);      // Code/data segment
    seg_descriptor_set_present(&new_gdt[4], 1);     // Present
    seg_descriptor_set_dpl(&new_gdt[4], 3);         // Ring 3
    seg_descriptor_set_granularity(&new_gdt[4], 1); // 4 KiB units
    seg_descriptor_set_DB_flag(&new_gdt[4], 1);     // DB flag
    seg_descriptor_set_l_flag(&new_gdt[4], 0);      // L flag
    seg_descriptor_set_avl(&new_gdt[4], 0);         // AVL flag

    // sixth descriptor is TSS segment for kernel
    // I won't create it as I have no knowledge about TSS yet
    gdt.base = new_gdt;
    gdt.limit = sizeof(new_gdt) - 1;
    // TODO: Ensure exceptions and NMIs are handled throughout the transition.
    set_gdt();
}
