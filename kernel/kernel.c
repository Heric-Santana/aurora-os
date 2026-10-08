#include <stdint.h>
#include <aurora/terminal.h>
#include <aurora/gdt.h>
#include <aurora/pci.h>
#include <aurora/serial.h>
#include <aurora/interrupts.h>
#include <aurora/keyboard.h>
#include <aurora/shell.h>
#include <aurora/system.h>
#include <aurora/pmm.h>
#include <aurora/paging.h>
#include <aurora/heap.h>
#include <aurora/ata.h>
#include <aurora/pit.h>
#include <aurora/scheduler.h>
#include <aurora/usermode.h>
#include <aurora/elf.h>
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002
void kernel_main(uint32_t magic,uint32_t multiboot_info){
 terminal_init();serial_init();gdt_init();
 terminal_write("Aurora OS 0.6-dev\nAurora Kernel / i386\n\n");
 serial_write("AURORA_BOOT_START\nAurora OS 0.6-dev\nAurora Kernel / i386\n");
 if(magic!=MULTIBOOT_BOOTLOADER_MAGIC){terminal_write("PANIC: invalid Multiboot magic\n");serial_write("AURORA_BOOT_FAIL: invalid Multiboot magic\n");for(;;)__asm__ volatile("cli; hlt");}
 terminal_write("Multiboot info: ");terminal_write_hex(multiboot_info);terminal_write("\n");serial_write("AURORA_MULTIBOOT_OK\n");
 system_init(multiboot_info);
 pmm_init(multiboot_info);
 paging_init();
 heap_init();
 pci_scan();ata_init();keyboard_init();pit_init(100);interrupts_init();shell_init();scheduler_init();
 serial_write("AURORA_BOOT_OK\n");
 usermode_self_test();
 int elfpid=elf_load_process("/HELLO.ELF");
 if(elfpid)serial_write("AURORA_ELF_BOOT_PROCESS_OK\n");else serial_write("AURORA_ELF_BOOT_PROCESS_FAIL\n");
 __asm__ volatile("sti");for(;;)__asm__ volatile("hlt");
}
