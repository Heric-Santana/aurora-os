#include <stdint.h>
#include <aurora/pmm.h>
#include <aurora/terminal.h>
#include <aurora/serial.h>
#define PAGE_SIZE 4096u
#define MAX_PHYS_MEM (1024u*1024u*1024u)
#define MAX_PAGES (MAX_PHYS_MEM/PAGE_SIZE)
#define BITMAP_BYTES (MAX_PAGES/8u)
#define MBI_FLAG_MODS (1u<<3)
#define MBI_FLAG_MMAP (1u<<6)
#define MBI_FLAG_CMDLINE (1u<<2)
#define MBI_FLAG_BOOTNAME (1u<<9)
#define IDENTITY_LIMIT (128u*1024u*1024u)
extern uint8_t kernel_start,kernel_end;
struct multiboot_info{uint32_t flags,mem_lower,mem_upper,boot_device,cmdline,mods_count,mods_addr,syms[4],mmap_length,mmap_addr;}__attribute__((packed));
struct mmap_entry{uint32_t size;uint64_t addr,len;uint32_t type;}__attribute__((packed));
struct module{uint32_t start,end,string,reserved;}__attribute__((packed));
static uint8_t bitmap[BITMAP_BYTES],reserved[BITMAP_BYTES];static uint32_t total,free_count,limit_pages;
static void bit_set(uint8_t*b,uint32_t i){b[i>>3]|=1u<<(i&7);}static void bit_clear(uint8_t*b,uint32_t i){b[i>>3]&=(uint8_t)~(1u<<(i&7));}static int bit_get(uint8_t*b,uint32_t i){return b[i>>3]&(1u<<(i&7));}
static void mark_free(uint32_t p){uint32_t i=p/PAGE_SIZE;if(i<limit_pages&&bit_get(bitmap,i)){bit_clear(bitmap,i);free_count++;}}
static void mark_used(uint32_t p){uint32_t i=p/PAGE_SIZE;if(i<limit_pages&&!bit_get(bitmap,i)){bit_set(bitmap,i);if(free_count)free_count--;}}
static void pmm_reset(void){
 /* Pages stay reserved until the boot memory map identifies usable RAM. */
 for(uint32_t i=0;i<BITMAP_BYTES;i++){bitmap[i]=0xFF;reserved[i]=0xFF;}
 total=free_count=0;limit_pages=IDENTITY_LIMIT/PAGE_SIZE;
}
static void mark_available(uint32_t p){uint32_t i=p/PAGE_SIZE;if(i<limit_pages){bit_clear(reserved,i);mark_free(p);}}
static void reserve_range(uint32_t a,uint32_t b){a&=~(PAGE_SIZE-1);b=(b+PAGE_SIZE-1)&~(PAGE_SIZE-1);for(uint32_t p=a;p<b&&p/PAGE_SIZE<limit_pages;p+=PAGE_SIZE){mark_used(p);bit_set(reserved,p/PAGE_SIZE);}}
static void reserve_string(uint32_t p){if(!p)return;uint32_t e=p;while(e<IDENTITY_LIMIT&&*(volatile uint8_t*)e)e++;if(e<IDENTITY_LIMIT)e++;reserve_range(p,e);}
void pmm_init(uint32_t info){
 pmm_reset();
 struct multiboot_info*m=(struct multiboot_info*)info;
 if(m&&(m->flags&MBI_FLAG_MMAP)){uint32_t p=m->mmap_addr,end=p+m->mmap_length;while(p<end){struct mmap_entry*e=(struct mmap_entry*)p;if(e->type==1){uint64_t first=(e->addr+PAGE_SIZE-1)&~((uint64_t)PAGE_SIZE-1),last=(e->addr+e->len)&~((uint64_t)PAGE_SIZE-1);if(last>IDENTITY_LIMIT)last=IDENTITY_LIMIT;for(uint64_t a=first;a<last;a+=PAGE_SIZE)mark_available((uint32_t)a);}p+=e->size+4;}}
 for(uint32_t i=0;i<limit_pages;i++)if(!bit_get(bitmap,i))total++;
 reserve_range(0,0x100000u);reserve_range((uint32_t)&kernel_start,(uint32_t)&kernel_end);reserve_range(info,info+sizeof(*m));
 if(m){if(m->flags&MBI_FLAG_MMAP)reserve_range(m->mmap_addr,m->mmap_addr+m->mmap_length);if(m->flags&MBI_FLAG_CMDLINE)reserve_string(m->cmdline);if(m->flags&MBI_FLAG_BOOTNAME)reserve_string(m->syms[3]);if((m->flags&MBI_FLAG_MODS)&&m->mods_count){reserve_range(m->mods_addr,m->mods_addr+m->mods_count*sizeof(struct module));struct module*mods=(struct module*)m->mods_addr;for(uint32_t i=0;i<m->mods_count;i++){reserve_range(mods[i].start,mods[i].end);reserve_string(mods[i].string);}}}
 serial_write("AURORA_PMM_READY\n");
}
uint32_t pmm_alloc_page(void){for(uint32_t i=0x100000u/PAGE_SIZE;i<limit_pages;i++)if(!bit_get(bitmap,i)){mark_used(i*PAGE_SIZE);return i*PAGE_SIZE;}return 0;}
void pmm_free_page(uint32_t addr){if(addr&(PAGE_SIZE-1))return;uint32_t i=addr/PAGE_SIZE;if(i<limit_pages&&!bit_get(reserved,i))mark_free(addr);}
uint32_t pmm_total_pages(void){return total;}uint32_t pmm_free_pages(void){return free_count;}
void pmm_print_info(void){terminal_write("PMM page size: 4096 bytes\nManaged pages: ");terminal_write_dec(total);terminal_write("\nFree pages: ");terminal_write_dec(free_count);terminal_write("\nFree memory: ");terminal_write_dec(free_count/256u);terminal_write(" MiB\n");}

