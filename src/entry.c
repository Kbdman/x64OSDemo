#include <boot_info.h>
#include <common.h>
#include <serial.h>
#include <gdt.h>
#include <physical_pages.h>
#include <efi.h>
#include <idt.h>
void parse_boot_info(boot_info_t *bootinfo)
{
    if (bootinfo->descriptor_version != EFI_MEMORY_DESCRIPTOR_VERSION)
    {
        log_error("not supported descriptor version %u, should be %u\n",
                  (unsigned int)bootinfo->descriptor_version, (unsigned int)EFI_MEMORY_DESCRIPTOR_VERSION);
        return;
    }
    log_debug("Boot info at %p\n", (void *)bootinfo);
    log_debug("Stack at %p\n", bootinfo->stack);
    init_physical_pages_map(bootinfo);
}
void entry(boot_info_t *bootinfo)
{

    init_serial();
    if (!init_log(bootinfo->command_line))
        log_warn("Invalid loglevel; using info\n");
    log_info("Serial initialized\n");
    get_gdt();
    show_gdt();

    init_idt();
    init_gdt();
    get_gdt();
    show_gdt();
    parse_boot_info(bootinfo);
    int c = 10;
    int d = 10;
    while (1)
    {
        log_info("c = %d, d = %d,d/c=%u\n", c, d, d / c);
        c--;
    }
}
