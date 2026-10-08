#include <stdint.h>
#include <aurora/system.h>
#include <aurora/terminal.h>

#define MBI_FLAG_MEM  (1u << 0)
#define MBI_FLAG_MMAP (1u << 6)

struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];
    uint32_t mmap_length;
    uint32_t mmap_addr;
} __attribute__((packed));

struct mmap_entry {
    uint32_t size;
    uint64_t addr;
    uint64_t len;
    uint32_t type;
} __attribute__((packed));

static struct multiboot_info *mbi;
static uint64_t usable_bytes;

static void cpuid(uint32_t leaf,uint32_t *a,uint32_t *b,uint32_t *c,uint32_t *d){
 __asm__ volatile("cpuid":"=a"(*a),"=b"(*b),"=c"(*c),"=d"(*d):"a"(leaf),"c"(0));
}
static void write_u64_mb(uint64_t bytes){
 terminal_write_dec((uint32_t)(bytes/(1024u*1024u))); terminal_write(" MiB");
}

void system_init(uint32_t multiboot_info){
 mbi=(struct multiboot_info*)multiboot_info; usable_bytes=0;
 if(mbi && (mbi->flags&MBI_FLAG_MMAP)){
   uint32_t p=mbi->mmap_addr, end=p+mbi->mmap_length;
   while(p<end){
     struct mmap_entry *e=(struct mmap_entry*)p;
     if(e->type==1) usable_bytes+=e->len;
     p+=e->size+sizeof(e->size);
   }
 } else if(mbi && (mbi->flags&MBI_FLAG_MEM)){
   usable_bytes=((uint64_t)mbi->mem_upper+1024u)*1024u;
 }
}

void system_print_cpuinfo(void){
 uint32_t a,b,c,d; char vendor[13];
 cpuid(0,&a,&b,&c,&d);
 ((uint32_t*)vendor)[0]=b; ((uint32_t*)vendor)[1]=d; ((uint32_t*)vendor)[2]=c; vendor[12]=0;
 terminal_write("CPU vendor: ");terminal_write(vendor);terminal_write("\n");
 cpuid(1,&a,&b,&c,&d);
 terminal_write("Family: ");terminal_write_dec(((a>>8)&0xF)+((a>>20)&0xFF));terminal_write(" Model: ");
 terminal_write_dec(((a>>4)&0xF)+(((a>>16)&0xF)<<4));terminal_write(" Stepping: ");terminal_write_dec(a&0xF);terminal_write("\n");
 terminal_write("Features: ");
 if(d&(1u<<0))terminal_write("FPU ");
 if(d&(1u<<4))terminal_write("TSC ");
 if(d&(1u<<23))terminal_write("MMX ");
 if(d&(1u<<25))terminal_write("SSE ");
 if(d&(1u<<26))terminal_write("SSE2 ");
 terminal_write("\n");
}

void system_print_meminfo(void){
 terminal_write("Usable RAM: ");write_u64_mb(usable_bytes);terminal_write("\n");
 if(mbi){
   terminal_write("Multiboot mmap: ");terminal_write((mbi->flags&MBI_FLAG_MMAP)?"yes":"no");terminal_write("\n");
 }
}
