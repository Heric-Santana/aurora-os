# Aurora OS

Aurora OS is an experimental operating system built from scratch as a learning and engineering project.

The project currently targets **32-bit x86 (i386)** computers with legacy BIOS boot. Its first physical reference platform is the Positivo MOBO 5950, while the kernel is designed to remain independent enough to support other x86 machines.

> Status: early development. Aurora OS is not yet suitable for daily use.

## Goals

- Build and understand an operating-system kernel from the ground up
- Keep the kernel small and understandable
- Support older x86 hardware
- Develop hardware detection and drivers incrementally
- Document the entire development process publicly

## Current architecture

```text
BIOS
  |
GRUB / Multiboot
  |
Aurora Kernel (i386)
  |-- GDT
  |-- IDT
  |-- PIC 8259
  |-- PIT timer
  |-- VGA text terminal
  |-- PS/2 keyboard
  |-- memory detection
  `-- Aurora Shell
```

## Current development commands

The early Aurora Shell is planned around diagnostic commands such as:

```text
help
clear
version
about
cpuinfo
meminfo
uptime
reboot
halt
```

## Roadmap

### Foundation
- [x] x86/i386 kernel entry
- [x] VGA text output
- [x] GDT
- [x] IDT
- [x] PIC
- [x] PIT timer
- [x] PS/2 keyboard foundation
- [x] Basic Aurora Shell
- [x] Multiboot memory information
- [ ] PCI enumeration
- [ ] Physical memory manager
- [ ] Paging
- [ ] Kernel heap

### Storage
- [ ] ATA/IDE driver
- [ ] Partition detection
- [ ] FAT filesystem
- [ ] File commands

### System
- [ ] User mode
- [ ] Processes and scheduler
- [ ] System calls
- [ ] Executable loader
- [ ] RTC and ACPI

### Hardware
- [ ] Framebuffer graphics
- [ ] Mouse
- [ ] USB
- [ ] Ethernet
- [ ] Wi-Fi
- [ ] Audio

## Development environment

Aurora OS is developed using C and x86 Assembly. Early builds use GRUB/Multiboot as the loader so kernel development can progress independently from a future Aurora bootloader.

The primary test environment is QEMU before builds are tested on physical hardware.

## Physical reference hardware

The first target machine is a Positivo MOBO 5950 educational netbook. Hardware-specific support will be added after PCI and device enumeration are available.

## Versioning

Development versions use the format:

```text
0.x-dev
```

Each meaningful milestone will be documented through commits and releases.

## Repository philosophy

This repository intentionally preserves the project's evolution. The goal is not only to produce a working operating system, but also to document the engineering decisions, experiments, failures and improvements made along the way.

## License

A project license has not been selected yet.
