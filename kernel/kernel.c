#include <stdint.h>
#include <aurora/terminal.h>
#include <aurora/pci.h>
#include <aurora/serial.h>

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

void kernel_main(uint32_t magic, uint32_t multiboot_info) {
    terminal_init();
    serial_init();

    terminal_write("Aurora OS 0.5-dev\n");
    terminal_write("Aurora Kernel / i386\n\n");
    serial_write("AURORA_BOOT_START\n");
    serial_write("Aurora OS 0.5-dev\n");
    serial_write("Aurora Kernel / i386\n");

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC) {
        terminal_write("PANIC: invalid Multiboot magic\n");
        serial_write("AURORA_BOOT_FAIL: invalid Multiboot magic\n");
        for (;;) __asm__ volatile ("cli; hlt");
    }

    terminal_write("Multiboot info: ");
    terminal_write_hex(multiboot_info);
    terminal_write("\n");
    serial_write("AURORA_MULTIBOOT_OK\n");

    pci_scan();

    terminal_write("\nAurora kernel idle.\n");
    serial_write("AURORA_BOOT_OK\n");
    for (;;) __asm__ volatile ("hlt");
}
