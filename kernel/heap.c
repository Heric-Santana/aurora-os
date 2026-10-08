#include <stdint.h>
#include <aurora/heap.h>
#include <aurora/pmm.h>
#include <aurora/serial.h>

#define PAGE_SIZE 4096u
#define HEAP_PAGES 16u
#define HEAP_SIZE (HEAP_PAGES*PAGE_SIZE)
static uint8_t *heap_base;
static uint32_t heap_offset;

void heap_init(void){
 /* First heap is intentionally simple: reserve contiguous physical pages.
    With identity paging, their physical addresses are directly usable. */
 uint32_t first=pmm_alloc_page();
 if(!first)return;
 heap_base=(uint8_t*)first;
 uint32_t previous=first;
 for(uint32_t i=1;i<HEAP_PAGES;i++){
   uint32_t p=pmm_alloc_page();
   if(!p || p!=previous+PAGE_SIZE){heap_base=0;return;}
   previous=p;
 }
 heap_offset=0;
 serial_write("AURORA_HEAP_READY\n");
}
void *kmalloc(uint32_t size){
 if(!heap_base||!size)return 0;
 size=(size+7u)&~7u;
 if(heap_offset+size>HEAP_SIZE)return 0;
 void *p=heap_base+heap_offset;heap_offset+=size;return p;
}
void kfree(void *ptr){(void)ptr; /* bump allocator: reclamation comes with the next heap revision */ }
int heap_self_test(void){
 uint32_t *a=(uint32_t*)kmalloc(sizeof(uint32_t));
 uint32_t *b=(uint32_t*)kmalloc(64);
 if(!a||!b||a==b)return 0;
 *a=0xA0A0BEEF; b[0]=0x12345678;
 return *a==0xA0A0BEEF && b[0]==0x12345678;
}
