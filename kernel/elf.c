#include <stdint.h>
#include <aurora/elf.h>
#include <aurora/fat.h>
#include <aurora/paging.h>
#include <aurora/pmm.h>
#include <aurora/scheduler.h>
#include <aurora/serial.h>
#define ELF_BUF_SIZE 16384u
#define USER_MIN 0x40000000u
#define USER_MAX 0xB0000000u
#define USER_STACK 0xBFFFE000u
static uint8_t image[ELF_BUF_SIZE];
typedef struct{uint8_t ident[16];uint16_t type,machine;uint32_t version,entry,phoff,shoff,flags;uint16_t ehsize,phentsize,phnum,shentsize,shnum,shstrndx;}__attribute__((packed)) ehdr_t;
typedef struct{uint32_t type,off,vaddr,paddr,filesz,memsz,flags,align;}__attribute__((packed)) phdr_t;
static int map_segment(uint32_t va,uint32_t memsz,uint32_t flags){
 uint32_t first=va&0xFFFFF000u,last=(va+memsz+0xFFFu)&0xFFFFF000u;
 for(uint32_t v=first;v<last;v+=4096u){if(paging_get_physical(v))continue;uint32_t p=pmm_alloc_page();if(!p||!paging_map_page(v,p,PAGING_USER|((flags&2u)?PAGING_WRITE:0))){if(p)pmm_free_page(p);return 0;}for(uint32_t i=0;i<4096u;i++)((volatile uint8_t*)v)[i]=0;}
 return 1;
}
int elf_load_process(const char*path){
 uint32_t size=0;if(!fat_read_file(path,image,sizeof(image),&size)||size<sizeof(ehdr_t)){serial_write("AURORA_ELF_READ_FAIL\n");return 0;}
 ehdr_t*h=(ehdr_t*)image;
 if(h->ident[0]!=0x7F||h->ident[1]!='E'||h->ident[2]!='L'||h->ident[3]!='F'||h->ident[4]!=1||h->ident[5]!=1||h->machine!=3||h->type!=2||h->phentsize!=sizeof(phdr_t)||h->phoff+(uint32_t)h->phnum*sizeof(phdr_t)>size){serial_write("AURORA_ELF_INVALID\n");return 0;}
 /* Shared page directory: reject overlapping ELF mappings before copying into read-only pages. */
 if(paging_get_physical(USER_STACK)){serial_write("AURORA_ELF_ADDRESS_BUSY\n");return 0;}
 for(uint16_t i=0;i<h->phnum;i++){
  phdr_t*p=(phdr_t*)(image+h->phoff+(uint32_t)i*h->phentsize);
  if(p->type!=1)continue;
  if(!p->memsz||p->memsz<p->filesz||p->vaddr<USER_MIN||p->vaddr>=USER_MAX||p->memsz>USER_MAX-p->vaddr){serial_write("AURORA_ELF_INVALID\n");return 0;}
  uint32_t first=p->vaddr&0xFFFFF000u;
  uint32_t last=(p->vaddr+p->memsz+0xFFFu)&0xFFFFF000u;
  for(uint32_t v=first;v<last;v+=4096u)if(paging_get_physical(v)){serial_write("AURORA_ELF_ADDRESS_BUSY\n");return 0;}
 }
 for(uint16_t i=0;i<h->phnum;i++){phdr_t*p=(phdr_t*)(image+h->phoff+(uint32_t)i*h->phentsize);if(p->type!=1)continue;if(p->memsz<p->filesz||p->off+p->filesz>size||p->vaddr<USER_MIN||p->vaddr+p->memsz>=USER_MAX||!map_segment(p->vaddr,p->memsz,p->flags)){serial_write("AURORA_ELF_MAP_FAIL\n");return 0;}for(uint32_t n=0;n<p->filesz;n++)((volatile uint8_t*)p->vaddr)[n]=image[p->off+n];}
 uint32_t sp=pmm_alloc_page();if(!sp||!paging_map_page(USER_STACK,sp,PAGING_USER|PAGING_WRITE)){if(sp)pmm_free_page(sp);serial_write("AURORA_ELF_MAP_FAIL\n");return 0;}
 uint32_t pid=scheduler_create_user_task(h->entry,USER_STACK+4096u);if(!pid){serial_write("AURORA_ELF_PROCESS_FAIL\n");return 0;}
 serial_write("AURORA_ELF32_OK\n");serial_write("AURORA_ELF_PROCESS_READY\n");return (int)pid;
}
