# x64 OS Learning Notes

These notes describe mechanisms implemented in the repository and concepts that help explain them. The project is still at an early stage; items under “Next steps” are learning directions, not features that are already implemented.

## Project Overview

The current boot flow is:

1. UEFI firmware starts `BOOTX64.EFI` and enters `efi_main` in [osloader/main.c](./osloader/main.c).
2. The loader reads `kernel.bin` from the ESP, loads it at physical address `0x100000`, and allocates a 2 MiB kernel stack starting at `0x600000`.
3. The loader obtains the UEFI memory map, prepares a `boot_info_t` defined in [boot_info/boot_info.h](./boot_info/boot_info.h), and calls `ExitBootServices`.
4. The loader sets the stack pointer to `0x800000`, puts the `boot_info_t *` in `RDI`, and jumps to the kernel entry point.
5. `_start` in [src/start.s](./src/start.s) calls the C function `entry`. [src/entry.c](./src/entry.c) initializes COM1 and logging, inspects the GDT, initializes the physical-page map and IDT, and then enters an idle loop.

`build.sh` first links the kernel ELF with CMake, converts it to a flat `kernel.bin` with `objcopy`, then builds the GNU-EFI loader and packages the ESP image. The linker layout is in [src/kernel.ld](./src/kernel.ld).

## Boot Protocol and UEFI Memory Map

- The loader and kernel pass data through `boot_info_t`, rather than relying on shared loader globals. The structure contains the stack address, memory-map address and size, descriptor size and version, and a UTF-16 command line.
- The UEFI memory map is a sequence of `EFI_MEMORY_DESCRIPTOR` entries. Each entry describes a physical memory region, including its type, start address, and page count. The kernel advances through entries using the firmware-provided `descriptor_size`, rather than assuming every entry has the size of the structure compiled into the kernel.
- `GetMemoryMap` can fail if its buffer is too small. The loader increases the buffer size and retries. On success, it uses the returned `MapKey` when calling `ExitBootServices`. After successfully exiting, the kernel takes over and must not rely on UEFI Boot Services.
- If `ExitBootServices` fails, the current loader returns an error instead of retrieving a fresh memory map and retrying. This is a possible boot-reliability improvement.
- After checking the descriptor version, the kernel scans `EfiConventionalMemory` entries to build its set of available pages. Memory-type names are listed in [src/common.c](./src/common.c).

## x86-64 Entry Point and Low-Level I/O

- [src/start.s](./src/start.s) is a minimal assembly entry point that calls the C entry point. The loader follows the x86-64 System V calling convention and passes the first argument in `RDI`, allowing `entry(boot_info_t *bootinfo)` to receive the boot information.
- [src/common.s](./src/common.s) implements `outport` and `inport`, using the `out` and `in` instructions to access I/O ports. COM1 initialization and character output are in [src/serial.c](./src/serial.c); logging and formatting are in [src/common.c](./src/common.c).
- The kernel uses COM1 at `0x3F8`, a conventional COM1 I/O-port base address on traditional PCs that QEMU also emulates. It is not a universal address defined by UEFI, and other hardware may use a different address. The loader's debugcon at `0x402` is a separate output channel.
- The default kernel log threshold is `info`. It can be changed at build time or with a `loglevel=error|warn|info|debug` boot argument. The loader places the command line in the boot information, and the kernel parses it during log initialization.
- [src/gdt.c](./src/gdt.c) uses `SGDT` to read and print the current GDT. This inspects the existing table; it does not install or rebuild one.

## Physical-Page Bitmap Allocator

The implementation is in [src/physical_pages.c](./src/physical_pages.c), with its interface and status definitions in [include/physical_pages.h](./include/physical_pages.h).

- A page is 4096 bytes. The bitmap uses 2 bits per page, so each byte encodes four pages: `00` free, `01` used, `10` reserved, and `11` undefined.
- Initialization fills the bitmap with `0xaa` (marking every page reserved), then marks UEFI conventional-memory regions as free. The pages occupied by the bitmap itself are marked as used.
- Page 0 is never returned by `allocate_page` or `allocate_page_at`. The automatic allocator searches in ascending page order for a contiguous free range; the address-specific allocator requires a page-aligned address. On success, allocated pages are marked as used.
- `free_page` only accepts a page-aligned range in which every page is marked as used. On failure it logs an error and does not partially free the range.
- [test/test_physical_pages.c](./test/test_physical_pages.c) covers bitmap updates, bounds, contiguous allocation, fragmentation, address-specific allocation, and freeing. The unit tests simulate the bitmap with host memory; they do not test initialization against a real firmware memory map.

## Current Limitations and Next Steps

- The project has not yet created its own page tables or managed paging, and it has not switched to a higher-half kernel. Loading at a fixed address does not mean the kernel has established virtual-memory mappings.
- [src/idt.c](./src/idt.c) currently defines the IDT, prints its initialization location, and provides a function to fill gate fields. It does not load the IDTR, register exception or interrupt handlers, or test interrupt handling. The gate setup function also does not currently set the code-segment selector.
- The GDT is only inspected and displayed. The project also does not yet have a heap allocator, timer, scheduler, keyboard input, or console.
- A practical next sequence is: implement and load a kernel-owned GDT(https://wiki.osdev.org/GDT_Tutorial#Flat_Setup) → build a kernel-owned IDT using its code-segment selector, load the IDTR, and add exception handlers → create page tables and verify address translation → improve the physical-memory allocator (for example, release handling and region metadata) → implement a kernel heap → add a timer and input devices.

## Build, Run, and Test

From the repository root:

```bash
./build.sh
./run.sh
```

Run host-side unit tests with:

```bash
cmake -S test -B build/tests
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```

See [README.md](./README.md) for debugging instructions, dependencies, and logging options.
