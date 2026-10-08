#include <stdint.h>
#include <aurora/pmm.h>
#include <aurora/terminal.h>
#include <aurora/serial.h>

#define PAGE_SIZE 4096u
#define MAX_PHYS_MEM (1024u*1024u*1024u)
#define MAX_PAGES (MAX_PHYS_MEM/PAGE_SIZE)
#define BITMAP_BYTES (MAX_PAGES/8u)
#define MBI_FLAG_MMAP (1u<<6)

extern uint8_t kernel_start;
extern uint8_t kernel_end;

struct multiboot_info {
 uint32_t flags,mem_lower,mem_upper,boot_device,cmdline,mods_count,mods_addr,syms[4],mmap_length,mmap_addr;
} __attribute__((packed));
struct mmap_entry { uint32_t size; uint64_t addr,len; uint32_t type; } __attribute__((packed));

static uint8_t bitmap[BITMAP_BYTES];
static uint32_t total,free_count;

static void mark_used(uint32_t p){uint32_t i=p/PAGE_SIZE; if(i<MAX_PAGES){uint8_t m=1u<<(i&7);if(!(bitmap[i>>3]&m)){bitmap[i>>3]|=m;if(free_count)free_count--;}}}
static void mark_free(uint32_t p){uint32_t i=p/PAGE_SIZE;if(i<MAX_PAGES){uint8_t m=1u<<(i&7);if(bitmap[i>>3]&m){bitmap[i>>3]&=(uint8_t)~m;free_count++;}}}
static int is_used(uint32_t i){return bitmap[i>>3]&(1u<<(i&7));}

void pmm_init(uint32_t info){
 for(uint32_t i=0;i<BITMAP_BYTES;i++)bitmap[i]=0xFF;
 total=MAX_PAGES;free_count=0;
 struct multiboot_info *m=(struct multiboot_info*)info;
 if(m && (m->flags&MBI_FLAG_MMAP)){
   uint32_t p=m->mmap_addr,end=p+m->mmap_length;
   while(p<end){
     struct mmap_entry *e=(struct mmap_entry*)p;
     if(e->type==1){
       uint64_t first=(e->addr+PAGE_SIZE-1)&~((uint64_t)PAGE_SIZE-1);
       uint64_t last=(e->addr+e->len)&~((uint64_t)PAGE_SIZE-1);
       if(last>MAX_PHYS_MEM)last=MAX_PHYS_MEM;
       for(uint64_t a=first;a<last;a+=PAGE_SIZE)mark_free((uint32_t)a);
     }
     p+=e->size+4;
   }
 }
 /* Never allocate legacy low memory or the kernel image itself. */
 for(uint32_t a=0;a<0x100000u;a+=PAGE_SIZE)mark_used(a);
 uint32_t ks=(uint32_t)&kernel_start & ~(PAGE_SIZE-1);
 uint32_t ke=((uint32_t)&kernel_end+PAGE_SIZE-1)&~(PAGE_SIZE-1);
 for(uint32_t a=ks;a<ke;a+=PAGE_SIZE)mark_used(a);
 serial_write("AURORA_PMM_READY\n");
}
uint32_t pmm_alloc_page(void){
 for(uint32_t i=0x100000u/PAGE_SIZE;i<MAX_PAGES;i++)if(!is_used(i)){mark_used(i*PAGE_SIZE);return i*PAGE_SIZE;}
 return 0;
}
void pmm_free_page(uint32_t addr){if(addr>=0x100000u)mark_free(addr&~(PAGE_SIZE-1));}
uint32_t pmm_total_pages(void){return total;}
uint32_t pmm_free_pages(void){return free_count;}
void pmm_print_info(void){
 terminal_write("PMM page size: 4096 bytes\nFree pages: ");terminal_write_dec(free_count);
 terminal_write("\nFree memory: ");terminal_write_dec(free_count/256u);terminal_write(" MiB\n");
}
