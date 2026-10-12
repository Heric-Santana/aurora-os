#include <stdint.h>
#include <aurora/terminal.h>
#include <aurora/gdt.h>
#include <aurora/pci.h>
#include <aurora/serial.h>
#include <aurora/interrupts.h>
#include <aurora/keyboard.h>
#include <aurora/mouse.h>
#include <aurora/shell.h>
#include <aurora/system.h>
#include <aurora/pmm.h>
#include <aurora/paging.h>
#include <aurora/heap.h>
#include <aurora/ata.h>
#include <aurora/bootdisk.h>
#include <aurora/pit.h>
#include <aurora/scheduler.h>
#include <aurora/usermode.h>
#include <aurora/elf.h>
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002
void kernel_main(uint32_t magic,uint32_t multiboot_info){
 terminal_init();serial_init();gdt_init();
 terminal_set_color(0x0Au);terminal_write("\n  A U R O R A\n");
 terminal_set_color(0x07u);terminal_write("  Aurora OS 0.6-dev  |  Starting your session\n\n");terminal_set_color(0x0Fu);
 serial_write("AURORA_BOOT_START\nAurora OS 0.6-dev\nAurora Kernel / i386\n");
 if(magic!=MULTIBOOT_BOOTLOADER_MAGIC){terminal_write("PANIC: invalid Multiboot magic\n");serial_write("AURORA_BOOT_FAIL: invalid Multiboot magic\n");for(;;)__asm__ volatile("cli; hlt");}
 terminal_write("Multiboot info: ");terminal_write_hex(multiboot_info);terminal_write("\n");serial_write("AURORA_MULTIBOOT_OK\n");
 system_init(multiboot_info);
 pmm_init(multiboot_info);
 paging_init();
 heap_init();
 bootdisk_init(multiboot_info);
 if(bootdisk_present())terminal_write("Embedded FAT16 disk: changes are temporary until reboot.\n");
 pci_scan();ata_init();keyboard_init();mouse_init();pit_init(100);interrupts_init();scheduler_init();shell_init();
 serial_write("AURORA_BOOT_OK\n");
 usermode_self_test();
 /* The kernel shell remains available as a recovery console, but normal boot
    now hands interactive control to the Ring3 shell from /BIN/SHELL.ELF. */
 int shell_pid=elf_load_process("/BIN/SHELL.ELF");
 if(shell_pid){serial_write("AURORA_USER_SHELL_BOOT_OK\n");}
 else{serial_write("AURORA_USER_SHELL_BOOT_FAIL\n");terminal_write("Ring3 shell unavailable; kernel recovery shell active.\n");}
 __asm__ volatile("sti");for(;;)__asm__ volatile("hlt");
}
