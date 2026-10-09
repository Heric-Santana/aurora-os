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
static int map_segment(uint32_t space,uint32_t va,uint32_t memsz,uint32_t flags){
 uint32_t first=va&0xFFFFF000u,last=(va+memsz+0xFFFu)&0xFFFFF000u;
 for(uint32_t v=first;v<last;v+=4096u){if(paging_get_physical_in(space,v))continue;uint32_t p=pmm_alloc_page();if(!p||!paging_map_page_in(space,v,p,PAGING_USER|((flags&2u)?PAGING_WRITE:0))){if(p)pmm_free_page(p);return 0;}for(uint32_t i=0;i<4096u;i++)((volatile uint8_t*)p)[i]=0;}
 return 1;
}
int elf_load_process_args(const char*path,const char*args){
 uint32_t size=0;if(!fat_read_file(path,image,sizeof(image),&size)||size<sizeof(ehdr_t)){serial_write("AURORA_ELF_READ_FAIL\n");return 0;}
 ehdr_t*h=(ehdr_t*)image;
 if(h->ident[0]!=0x7F||h->ident[1]!='E'||h->ident[2]!='L'||h->ident[3]!='F'||h->ident[4]!=1||h->ident[5]!=1||h->machine!=3||h->type!=2||h->phentsize!=sizeof(phdr_t)||h->phoff+(uint32_t)h->phnum*sizeof(phdr_t)>size){serial_write("AURORA_ELF_INVALID\n");return 0;}
 uint32_t space=paging_create_address_space();if(!space){serial_write("AURORA_ELF_MAP_FAIL\n");return 0;}
 for(uint16_t i=0;i<h->phnum;i++){
  phdr_t*seg=(phdr_t*)(image+h->phoff+(uint32_t)i*h->phentsize);if(seg->type!=1)continue;
  if(!seg->memsz||seg->memsz<seg->filesz||seg->off>size||seg->filesz>size-seg->off||seg->vaddr<USER_MIN||seg->vaddr>=USER_MAX||seg->memsz>USER_MAX-seg->vaddr||!map_segment(space,seg->vaddr,seg->memsz,seg->flags)){serial_write("AURORA_ELF_MAP_FAIL\n");return 0;}
  for(uint32_t n=0;n<seg->filesz;n++){uint32_t pa=paging_get_physical_in(space,seg->vaddr+n);if(!pa){serial_write("AURORA_ELF_MAP_FAIL\n");return 0;}*(volatile uint8_t*)pa=image[seg->off+n];}
 }
 uint32_t sp=pmm_alloc_page();if(!sp||!paging_map_page_in(space,USER_STACK,sp,PAGING_USER|PAGING_WRITE)){if(sp)pmm_free_page(sp);serial_write("AURORA_ELF_MAP_FAIL\n");return 0;}
 for(uint32_t i=0;i<4096u;i++)((volatile uint8_t*)sp)[i]=0;
 uint32_t argc=1u,argbytes=0u; const char*p=args; while(p&&*p){while(*p==' ')p++;if(!*p)break;argc++;while(*p&&*p!=' '){argbytes++;p++;}argbytes++;}\n uint32_t pathlen=0;while(path[pathlen])pathlen++;pathlen++;argbytes+=pathlen;\n if(argbytes>1024u||argc>32u){serial_write("AURORA_ELF_ARGS_FAIL\\n");return 0;}\n uint32_t top=USER_STACK+4096u,strings=top-argbytes;uint32_t cursor=strings;\n uint32_t argv_top=(strings&~3u)-(argc+1u)*4u;uint32_t*argv=(uint32_t*)(sp+(argv_top-USER_STACK));\n for(uint32_t n=0;n<pathlen;n++)((uint8_t*)sp)[cursor-USER_STACK+n]=(uint8_t)path[n];argv[0]=cursor;cursor+=pathlen;\n uint32_t ai=1u;p=args;while(p&&*p){while(*p==' ')p++;if(!*p)break;argv[ai++]=cursor;while(*p&&*p!=' '){((uint8_t*)sp)[cursor-USER_STACK]=(uint8_t)*p;cursor++;p++;}((uint8_t*)sp)[cursor-USER_STACK]=0;cursor++;}\n argv[argc]=0;uint32_t useresp=argv_top-12u;uint32_t*frame=(uint32_t*)(sp+(useresp-USER_STACK));frame[0]=0;frame[1]=argc;frame[2]=argv_top;\n uint32_t pid=scheduler_create_user_task_space(h->entry,useresp,space);if(!pid){serial_write("AURORA_ELF_PROCESS_FAIL\n");return 0;}
 serial_write("AURORA_PROCESS_ADDRESS_SPACE_OK\n");
 serial_write("AURORA_ELF32_OK\n");serial_write("AURORA_ELF_PROCESS_READY\n");return (int)pid;
}

int elf_load_process(const char*path){return elf_load_process_args(path,0);}
