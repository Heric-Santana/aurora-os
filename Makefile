CC := gcc
AS := nasm
LD := ld
CFLAGS = -m32 -ffreestanding -fno-pie -fno-stack-protector -Wall -Wextra -Iinclude
LDFLAGS = -m elf_i386 -T linker.ld
OBJS = build/boot.o build/gdt_asm.o build/gdt.o build/usermode_asm.o build/isr.o build/interrupts.o build/kernel.o build/panic.o build/system.o build/pmm.o build/paging.o build/heap.o build/scheduler.o build/usermode.o build/elf.o build/vga.o build/pci.o build/ata.o build/bootdisk.o build/fat.o build/serial.o build/pit.o build/keyboard.o build/mouse.o build/shell.o
all: build/aurora-kernel.elf userland
build:
	mkdir -p build

USER_CFLAGS = -m32 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -nostdlib -Wall -Wextra -Iuserland/include
USER_LDFLAGS = -m elf_i386 -T userland/linker.ld
USER_APPS = HELLOC CAT WRITE ECHO LS SPAWN SHELL CWDCHECK PROCCHK COPYCHK READCHK LIFECHK APPTEST
userland: $(addprefix build/,$(addsuffix .ELF,$(USER_APPS)))
build/user-crt0.o: userland/crt0.S | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/libaurora.o: userland/lib/aurora.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/user-hello.o: userland/apps/hello.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/user-cat.o: userland/apps/cat.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/user-write.o: userland/apps/write.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/user-echo.o: userland/apps/echo.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/user-ls.o: userland/apps/ls.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/user-spawn.o: userland/apps/spawn.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/user-shell.o: userland/apps/shell.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/HELLOC.ELF: build/user-crt0.o build/libaurora.o build/user-hello.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-hello.o -o $@
build/CAT.ELF: build/user-crt0.o build/libaurora.o build/user-cat.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-cat.o -o $@
build/WRITE.ELF: build/user-crt0.o build/libaurora.o build/user-write.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-write.o -o $@
build/ECHO.ELF: build/user-crt0.o build/libaurora.o build/user-echo.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-echo.o -o $@
build/LS.ELF: build/user-crt0.o build/libaurora.o build/user-ls.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-ls.o -o $@
build/SPAWN.ELF: build/user-crt0.o build/libaurora.o build/user-spawn.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-spawn.o -o $@
build/SHELL.ELF: build/user-crt0.o build/libaurora.o build/user-shell.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-shell.o -o $@

build/boot.o: arch/x86/boot.asm | build
	$(AS) -f elf32 $< -o $@
build/gdt_asm.o: arch/x86/gdt.asm | build
	$(AS) -f elf32 $< -o $@
build/gdt.o: arch/x86/gdt.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/usermode_asm.o: arch/x86/usermode.asm | build
	$(AS) -f elf32 $< -o $@
build/isr.o: arch/x86/interrupts.asm | build
	$(AS) -f elf32 $< -o $@
build/interrupts.o: arch/x86/interrupts.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/kernel.o: kernel/kernel.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/panic.o: kernel/panic.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/system.o: kernel/system.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/pmm.o: kernel/pmm.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/paging.o: kernel/paging.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/heap.o: kernel/heap.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/scheduler.o: kernel/scheduler.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/usermode.o: kernel/usermode.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/elf.o: kernel/elf.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/vga.o: drivers/vga.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/pci.o: drivers/pci.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/ata.o: drivers/ata.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/bootdisk.o: drivers/bootdisk.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/mouse.o: drivers/mouse.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/fat.o: fs/fat.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/serial.o: drivers/serial.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/pit.o: drivers/pit.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/keyboard.o: drivers/keyboard.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/shell.o: shell/shell.c | build
	$(CC) $(CFLAGS) -c $< -o $@
build/aurora-kernel.elf: $(OBJS)
	$(LD) $(LDFLAGS) $(OBJS) -o $@
clean:
	rm -rf build
.PHONY: all clean userland

build/user-apptest.o: userland/apps/apptest.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/APPTEST.ELF: build/user-crt0.o build/libaurora.o build/user-apptest.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-apptest.o -o $@

build/user-lifecheck.o: userland/apps/lifecheck.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/LIFECHK.ELF: build/user-crt0.o build/libaurora.o build/user-lifecheck.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-lifecheck.o -o $@

build/user-cwdcheck.o: userland/apps/cwdcheck.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/CWDCHECK.ELF: build/user-crt0.o build/libaurora.o build/user-cwdcheck.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-cwdcheck.o -o $@

build/user-proccheck.o: userland/apps/proccheck.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/PROCCHK.ELF: build/user-crt0.o build/libaurora.o build/user-proccheck.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-proccheck.o -o $@

build/user-copycheck.o: userland/apps/copycheck.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/COPYCHK.ELF: build/user-crt0.o build/libaurora.o build/user-copycheck.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-copycheck.o -o $@


build/user-readcheck.o: userland/apps/readcheck.c | build
	$(CC) $(USER_CFLAGS) -c $< -o $@
build/READCHK.ELF: build/user-crt0.o build/libaurora.o build/user-readcheck.o userland/linker.ld
	$(LD) $(USER_LDFLAGS) build/user-crt0.o build/libaurora.o build/user-readcheck.o -o $@

# Fast host-side regression tests (requires gcc-multilib; no QEMU or ISO).
test-fast:
	bash scripts/test-fast.sh
.PHONY: test-fast
