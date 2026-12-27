#include <efi.h>
#include <efilib.h>
#include <boot_info.h>
#define KERNEL_ADDR 0x100000
#define STACK_ADDR 0x800000
#define STACK_SIZE 0x200000
#define PAGE_SIZE 4096
#define NOSLEEP 1
#ifndef DEFAULT_KERNEL_COMMAND_LINE
#define DEFAULT_KERNEL_COMMAND_LINE L"loglevel=info"
#endif
static EFI_SYSTEM_TABLE *st = NULL;

static inline void outb(unsigned short port, unsigned char value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void debugcon_write_char(char c)
{
    outb(0x402, (unsigned char)c);
}

static void debugcon_write_string(const char *s)
{
    while (*s != '\0')
    {
        if (*s == '\n')
        {
            debugcon_write_char('\r');
        }
        debugcon_write_char(*s++);
    }
}

void Sleep(UINTN milliseconds)
{
    if (NOSLEEP)
        return;
    EFI_STATUS status = uefi_call_wrapper(st->BootServices->Stall, 1, milliseconds * 1000);
    if (EFI_ERROR(status))
    {
        debugcon_write_string("[DEBUGCON] Stall failed\n");
    }
}

static const CHAR16 *MemoryTypeName(EFI_MEMORY_TYPE type)
{
    switch (type)
    {
    case EfiReservedMemoryType:
        return L"EfiReservedMemoryType";
    case EfiLoaderCode:
        return L"EfiLoaderCode";
    case EfiLoaderData:
        return L"EfiLoaderData";
    case EfiBootServicesCode:
        return L"EfiBootServicesCode";
    case EfiBootServicesData:
        return L"EfiBootServicesData";
    case EfiRuntimeServicesCode:
        return L"EfiRuntimeServicesCode";
    case EfiRuntimeServicesData:
        return L"EfiRuntimeServicesData";
    case EfiConventionalMemory:
        return L"EfiConventionalMemory";
    case EfiUnusableMemory:
        return L"EfiUnusableMemory";
    case EfiACPIReclaimMemory:
        return L"EfiACPIReclaimMemory";
    case EfiACPIMemoryNVS:
        return L"EfiACPIMemoryNVS";
    case EfiMemoryMappedIO:
        return L"EfiMemoryMappedIO";
    case EfiMemoryMappedIOPortSpace:
        return L"EfiMemoryMappedIOPortSpace";
    case EfiPalCode:
        return L"EfiPalCode";
    case EfiPersistentMemory:
        return L"EfiPersistentMemory";
    case EfiUnacceptedMemoryType:
        return L"EfiUnacceptedMemoryType";
    default:
        return L"Unknown";
    }
}
EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_STATUS status;
    UINTN MemoryMapSize = 0;
    EFI_MEMORY_DESCRIPTOR *MemoryMap = NULL;
    UINTN MapKey = 0;
    UINTN DescriptorSize = 0;
    UINT32 DescriptorVersion = 0;

    InitializeLib(ImageHandle, SystemTable);
    st = SystemTable;

    debugcon_write_string("[DEBUGCON] Hello from OVMF debugcon\n");
    Print(L"Hello from GNU-EFI!\r\nFirmware Vendor: %s\r\n", SystemTable->FirmwareVendor);

    EFI_DEVICE_PATH_TO_TEXT_PROTOCOL *DevicePathToText = NULL;
    {

        CHAR16 *VariableName = NULL;
        status = uefi_call_wrapper(SystemTable->BootServices->AllocatePages, 4, AllocateAnyPages, EfiLoaderData, 1, &VariableName);
        if (EFI_ERROR(status))
        {
            Print(L"AllocatePages failed: %r\r\n", status);
            return status;
        }
        VariableName[0] = L'\0';
        UINTN VariableNameSize = 4096;
        EFI_GUID VendorGuid = {0};
        while (1)
        {
            VariableNameSize = 4096;
            status = uefi_call_wrapper(SystemTable->RuntimeServices->GetNextVariableName, 3, &VariableNameSize, VariableName, &VendorGuid);
            if (EFI_ERROR(status))
            {
                if (status != EFI_NOT_FOUND)
                    Print(L"GetNextVariableName failed: %r\r\n", status);
                break;
            }
            // Print(L"VariableName: %s\r\n", VariableName);
        }
        status = uefi_call_wrapper(SystemTable->BootServices->FreePages, 2, (EFI_PHYSICAL_ADDRESS)(UINTN)VariableName, 1);
        if (EFI_ERROR(status))
        {
            Print(L"FreePages for VariableName failed: %r\r\n", status);
            return status;
        }
        Sleep(1000);
    }
    {
        EFI_LOADED_IMAGE *LoadedImage = NULL;
        status = uefi_call_wrapper(SystemTable->BootServices->HandleProtocol, 3, ImageHandle, &gEfiLoadedImageProtocolGuid, (VOID **)&LoadedImage);

        if (EFI_ERROR(status))
        {
            Print(L"HandleProtocol failed: %r\r\n", status);
            return status;
        }
        Print(L"LoadedImage: %p\r\n", LoadedImage);
        Print(L"LoadedImage->ImageBase: %p\r\n", LoadedImage->ImageBase);

        Sleep(5000);
        Print(L"LoadedImage->ImageSize: %lu\r\n", LoadedImage->ImageSize);
        EFI_DEVICE_PATH *FilePath = LoadedImage->FilePath;
        bool found = false;
        while (FilePath->Type != END_DEVICE_PATH_TYPE || FilePath->SubType != END_ENTIRE_DEVICE_PATH_SUBTYPE)
        {
            Print(L"LoadedImage->FilePath Type: %u\r\n", FilePath->Type);
            Print(L"LoadedImage->FilePath SubType: %u\r\n", FilePath->SubType);
            if (FilePath->Type == MEDIA_DEVICE_PATH && FilePath->SubType == MEDIA_FILEPATH_DP)
            {

                FILEPATH_DEVICE_PATH *FilePathNode = (FILEPATH_DEVICE_PATH *)FilePath;
                Print(L"LoadedImage->FilePathNode->PathName: %s\r\n", FilePathNode->PathName);
                found = true;
            }
            FilePath = NextDevicePathNode(FilePath);
        }
        if (!found)
        {
            Print(L"Not pressumed valid FilePath\r\n");
            return EFI_SUCCESS;
        }
        Print(L"HandleProtocol for SimpleFileSystem.\r\n");
        EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs_protocol;
        status = uefi_call_wrapper(SystemTable->BootServices->HandleProtocol, 3, LoadedImage->DeviceHandle, &gEfiSimpleFileSystemProtocolGuid, (VOID **)&fs_protocol);
        if (EFI_ERROR(status))
        {
            Print(L"HandleProtocol for SimpleFileSystem failed: %r\r\n", status);
            return status;
        }

        Print(L"HandleProtocol for SimpleFileSystem Finish.\r\n");
        EFI_FILE_PROTOCOL *file_proto;
        status = uefi_call_wrapper(fs_protocol->OpenVolume, 2, fs_protocol, &file_proto);
        if (EFI_ERROR(status))
        {
            Print(L"OpenVolume failed: %r\r\n", status);
            return status;
        }
        Print(L"Opened volume successfully.\r\n");
        Print(L"Opening kernel.bin...\r\n");
        EFI_FILE_PROTOCOL *kernel_file;
        status = uefi_call_wrapper(file_proto->Open, 5, file_proto, &kernel_file, L"kernel.bin", EFI_FILE_MODE_READ, 0);
        if (EFI_ERROR(status))
        {
            Print(L"Opening kernel.bin failed: %r\r\n", status);
            return status;
        }
        Print(L"Opened kernel.bin successfully.\r\n");
        EFI_FILE_INFO *file_info;
        UINTN file_info_size = sizeof(EFI_FILE_INFO) + 1024;
        file_info = AllocatePool(file_info_size);
        status = uefi_call_wrapper(kernel_file->GetInfo, 4, kernel_file, &gEfiFileInfoGuid, &file_info_size, file_info);
        if (EFI_ERROR(status))
        {
            Print(L"GetInfo for kernel.bin failed: %r\r\n", status);
            return status;
        }
        Print(L"kernel.bin file size: %lu\r\n", file_info->FileSize);
        UINT64 kernel_file_size = file_info->FileSize;
        FreePool(file_info);
        UINT8 *kernel_buffer = (UINT8 *)0x100000;
        status = uefi_call_wrapper(SystemTable->BootServices->AllocatePages, 4, AllocateAddress, EfiLoaderData, EFI_SIZE_TO_PAGES(kernel_file_size), (EFI_PHYSICAL_ADDRESS *)&kernel_buffer);
        if (EFI_ERROR(status))
        {
            Print(L"AllocatePages for kernel buffer failed: %r\r\n", status);
            return status;
        }
        Print(L"Kernel buffer allocated at: 0x%lx\r\n", kernel_buffer);
        status = uefi_call_wrapper(kernel_file->Read, 3, kernel_file, &kernel_file_size, kernel_buffer);
        if (EFI_ERROR(status))
        {
            Print(L"Reading kernel.bin failed: %r\r\n", status);
            return status;
        }
        Print(L"Load kernel.bin successfully.\r\n");
        UINT8 *stack_buffer = (UINT8 *)STACK_ADDR - STACK_SIZE;
        status = uefi_call_wrapper(SystemTable->BootServices->AllocatePages, 4, AllocateAddress, EfiLoaderData, EFI_SIZE_TO_PAGES(STACK_SIZE), (EFI_PHYSICAL_ADDRESS *)&stack_buffer);
        if (EFI_ERROR(status))
        {
            Print(L"AllocatePages for stack buffer failed: %r\r\n", status);
            return status;
        }
        Print(L"Stack buffer allocated at: 0x%lx\r\n", stack_buffer);
        boot_info_t *bootinfo = NULL;
        status = uefi_call_wrapper(SystemTable->BootServices->AllocatePool, 3,
                                   EfiLoaderData, sizeof(*bootinfo), (void **)&bootinfo);
        if (EFI_ERROR(status))
        {
            Print(L"AllocatePool for boot info failed: %r\r\n", status);
            return status;
        }
        if ((LoadedImage->LoadOptionsSize % sizeof(CHAR16)) != 0 ||
            (LoadedImage->LoadOptionsSize != 0 && LoadedImage->LoadOptions == NULL))
        {
            Print(L"Invalid UEFI load options\r\n");
            return EFI_INVALID_PARAMETER;
        }
        UINTN option_count = LoadedImage->LoadOptionsSize / sizeof(CHAR16);
        const CHAR16 *options = LoadedImage->LoadOptions;
        static const CHAR16 default_command_line[] = DEFAULT_KERNEL_COMMAND_LINE;
        _Static_assert(sizeof(default_command_line) / sizeof(default_command_line[0]) <
                           BOOT_COMMAND_LINE_CAPACITY,
                       "Default kernel command line is too long");
        UINTN command_index = 0;
        while (default_command_line[command_index] != 0)
        {
            bootinfo->command_line[command_index] = default_command_line[command_index];
            command_index++;
        }
        if (option_count != 0 && options[0] != 0)
            bootinfo->command_line[command_index++] = ' ';
        UINTN option_index = 0;
        while (option_index < option_count && options[option_index] != 0)
        {
            if (command_index >= BOOT_COMMAND_LINE_CAPACITY - 1)
            {
                Print(L"Combined kernel command line is too long\r\n");
                return EFI_BAD_BUFFER_SIZE;
            }
            bootinfo->command_line[command_index++] = options[option_index];
            option_index++;
        }
        bootinfo->command_line[command_index] = 0;
        Print(L"Boot info allocated at: 0x%lx\r\n", bootinfo);
        {
            int pages_needed = 1;
            int allocated_pages = 0;
            while (1)
            {
                if (MemoryMap != NULL)
                {
                    status = uefi_call_wrapper(SystemTable->BootServices->FreePages, 2, (EFI_PHYSICAL_ADDRESS)(UINTN)MemoryMap, allocated_pages);
                    if (EFI_ERROR(status))
                    {
                        Print(L"Free Old Pages failed: %r\r\n", status);
                        return status;
                    }
                }

                Print(L"AllocatePages for %d pages (type: %s)\r\n", pages_needed, MemoryTypeName(EfiLoaderData));
                status = uefi_call_wrapper(SystemTable->BootServices->AllocatePages, 4, AllocateAnyPages, EfiLoaderData, pages_needed, (EFI_PHYSICAL_ADDRESS *)&MemoryMap);
                if (EFI_ERROR(status))
                {
                    Print(L"AllocatePages failed: %r\r\n", status);
                    return status;
                }
                allocated_pages = pages_needed;

                MemoryMapSize = PAGE_SIZE * pages_needed;
                status = uefi_call_wrapper(SystemTable->BootServices->GetMemoryMap, 5, &MemoryMapSize, MemoryMap, &MapKey, &DescriptorSize, &DescriptorVersion);
                if (EFI_ERROR(status))
                {
                    Print(L"GetMemoryMap failed: %r\r\n", status);
                    pages_needed++;
                    continue;
                }
                else
                {
                    status = uefi_call_wrapper(SystemTable->BootServices->ExitBootServices, 2, ImageHandle, MapKey);
                    if (EFI_ERROR(status))
                    {
                        Print(L"ExitBootServices failed: %r\r\n", status);
                        return status;
                    }
                    break;
                }
            }
        }

        bootinfo->stack = (void *)(UINTN)STACK_ADDR;
        bootinfo->memory_map = MemoryMap;
        bootinfo->memory_map_size = MemoryMapSize;
        bootinfo->map_key = MapKey;
        bootinfo->descriptor_size = DescriptorSize;
        bootinfo->descriptor_version = DescriptorVersion;
        void (*kernel_entry)(void) = (void (*)(void))kernel_buffer;
        asm volatile("movq %0, %%rsp" : : "r"(stack_buffer + STACK_SIZE));
        asm volatile("movq %0, %%rdi" : : "r"(bootinfo));
        asm volatile("jmp *%0" : : "r"(kernel_entry));
    }
    debugcon_write_string("[DEBUGCON] Done. Exiting application.\n");
    Print(L"Done. Exiting application.\r\n");

    return EFI_SUCCESS;
}
