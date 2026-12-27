#ifndef COMMON_H
#define COMMON_H
#include <efi.h>
#define PAGE_SIZE 4096
void outport(unsigned short port, unsigned char value);
unsigned char inport(unsigned short port);
void print_string(const char *str);
void print_hex(unsigned long value);
/* Serial formatter: %s, %c, %d, %u, %x, %p, %% with width, -, 0, and integer l. */
/* Pointer width excludes the 0x prefix. */
void printf(const char *format, ...);
typedef enum
{
    LOG_ERROR,
    LOG_WARN,
    LOG_INFO,
    LOG_DEBUG
} log_level_t;
int init_log(const uint16_t *command_line);
void log_message(log_level_t level, const char *format, ...);
#define log_error(...) log_message(LOG_ERROR, __VA_ARGS__)
#define log_warn(...) log_message(LOG_WARN, __VA_ARGS__)
#define log_info(...) log_message(LOG_INFO, __VA_ARGS__)
#define log_debug(...) log_message(LOG_DEBUG, __VA_ARGS__)
const char *MemoryTypeName(EFI_MEMORY_TYPE type);
uint64_t upround(uint64_t value, uint64_t alignment);
void *upround_to_page(void *address);
void memset(void *ptr, unsigned char value, uint64_t size);
#endif // COMMON_H
