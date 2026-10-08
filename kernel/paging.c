#include <stdint.h>
#include <aurora/paging.h>
#include <aurora/serial.h>

#define PAGE_PRESENT 0x001u
#define PAGE_WRITE   0x002u
#define PAGE_SIZE    4096u
#define TABLE_SPAN   (4u*1024u*1024u)

static uint32_t page_directory[1024] __attribute__((aligned(4096)));
static uint32_t page_tables[32][1024] __attribute__((aligned(4096)));
static int enabled;

void paging_init(void){
 /* Identity-map the first 128 MiB so the current kernel, VGA, Multiboot
    structures and QEMU test environment remain reachable after PG is set. */
 for(uint32_t d=0;d<1024;d++)page_directory[d]=0;
 for(uint32_t t=0;t<32;t++){
   for(uint32_t p=0;p<1024;p++){
     uint32_t phys=t*TABLE_SPAN+p*PAGE_SIZE;
     page_tables[t][p]=phys|PAGE_PRESENT|PAGE_WRITE;
   }
   page_directory[t]=((uint32_t)&page_tables[t][0])|PAGE_PRESENT|PAGE_WRITE;
 }
 uint32_t cr3=(uint32_t)page_directory;
 __asm__ volatile("mov %0, %%cr3"::"r"(cr3):"memory");
 uint32_t cr0;
 __asm__ volatile("mov %%cr0, %0":"=r"(cr0));
 cr0|=0x80000000u;
 __asm__ volatile("mov %0, %%cr0"::"r"(cr0):"memory");
 __asm__ volatile("jmp 1f\n1:");
 enabled=1;
 serial_write("AURORA_PAGING_READY\n");
}
int paging_enabled(void){return enabled;}
uint32_t paging_directory_address(void){return (uint32_t)page_directory;}
