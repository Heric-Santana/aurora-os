# Aurora OS Architecture

## Target

Aurora OS currently targets 32-bit x86 systems booting through legacy BIOS and Multiboot.

## Boot path

```
BIOS -> GRUB -> _start -> kernel_main
```

GRUB supplies the Multiboot magic value and information structure. The assembly entry point creates an initial kernel stack and transfers control to C.

## Kernel model

Aurora Kernel is being developed as a small modular monolithic kernel. Hardware-facing code lives under `drivers/` and architecture-specific startup code under `arch/x86/`.

## 0.5-dev milestone

The first 0.5-dev source baseline introduces PCI Configuration Mechanism #1 enumeration through I/O ports `0xCF8` and `0xCFC`.

This is important for the physical MOBO 5950 target because Aurora can discover PCI devices by Vendor ID, Device ID and class instead of relying on assumptions about the hardware.

## Next steps

1. Multiboot memory-map parser
2. Physical page allocator
3. 32-bit paging
4. Kernel heap
5. Interactive `lspci` / `hardware` shell integration
