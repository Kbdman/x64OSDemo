#ifndef BOOT_INFO_H
#define BOOT_INFO_H
#include <stdint.h>
#include <efi.h>
#define BOOT_COMMAND_LINE_CAPACITY 512
typedef struct
{
    void *stack;
    EFI_MEMORY_DESCRIPTOR *memory_map;
    uint64_t memory_map_size;
    uint64_t map_key;
    uint64_t descriptor_size;
    uint32_t descriptor_version;
    uint16_t command_line[BOOT_COMMAND_LINE_CAPACITY];
} boot_info_t;
#endif
