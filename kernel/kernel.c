#include <stdint.h>
#include <aurora/terminal.h>
#include <aurora/pci.h>

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

void kernel_main(uint32_t magic, uint32_t multiboot_info) {
    terminal_init();
    terminal_write("Aurora OS 0.5-dev\n");
    terminal_write("Aurora Kernel / i386\n\n");

    if (magic != MULTIBOOT_BOOTLOADER_MAGIC) {
        terminal_write("PANIC: invalid Multiboot magic\n");
        for (;;) __asm__ volatile ("cli; hlt");
    }

    terminal_write("Multiboot info: ");
    terminal_write_hex(multiboot_info);
    terminal_write("\n");

    pci_scan();

    terminal_write("\nAurora kernel idle.\n");
    for (;;) __asm__ volatile ("hlt");
}
