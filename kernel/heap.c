#include <stdint.h>
#include <aurora/heap.h>
#include <aurora/pmm.h>
#include <aurora/paging.h>
#include <aurora/serial.h>

#define PAGE_SIZE 4096u
#define HEAP_BASE 0xD0000000u
#define HEAP_INITIAL_PAGES 4u
#define HEAP_MAX_PAGES 4096u
#define ALIGN8(x) (((x)+7u)&~7u)
typedef struct block {uint32_t size;uint32_t free;struct block*next;} block_t;
static block_t *head;static uint32_t heap_pages;

static int grow(uint32_t need){
 if(need>HEAP_MAX_PAGES*PAGE_SIZE-sizeof(block_t)-PAGE_SIZE)return 0;
 uint32_t bytes=ALIGN8(need)+sizeof(block_t),pages=(bytes+PAGE_SIZE-1)/PAGE_SIZE;
 if(pages>HEAP_MAX_PAGES-heap_pages)return 0;
 uint32_t start=heap_pages;
 for(uint32_t i=0;i<pages;i++){uint32_t p=pmm_alloc_page();if(!p){for(uint32_t j=start;j<heap_pages;j++){uint32_t v=HEAP_BASE+j*PAGE_SIZE,q=paging_get_physical(v);paging_unmap_page(v);if(q)pmm_free_page(q);}heap_pages=start;return 0;}uint32_t v=HEAP_BASE+heap_pages*PAGE_SIZE;if(!paging_map_page(v,p,2u)){pmm_free_page(p);for(uint32_t j=start;j<heap_pages;j++){uint32_t x=HEAP_BASE+j*PAGE_SIZE,q=paging_get_physical(x);paging_unmap_page(x);if(q)pmm_free_page(q);}heap_pages=start;return 0;}heap_pages++;}
 block_t*n=(block_t*)(HEAP_BASE+start*PAGE_SIZE);n->size=pages*PAGE_SIZE-sizeof(block_t);n->free=1;n->next=0;
 if(!head)head=n;else{block_t*b=head;while(b->next)b=b->next;if(b->free&&(uint8_t*)b+sizeof(block_t)+b->size==(uint8_t*)n){b->size+=sizeof(block_t)+n->size;}else b->next=n;}return 1;
}
static void split(block_t*b,uint32_t size){if(b->size>=size+sizeof(block_t)+8){block_t*n=(block_t*)((uint8_t*)b+sizeof(block_t)+size);n->size=b->size-size-sizeof(block_t);n->free=1;n->next=b->next;b->next=n;b->size=size;}}
static void coalesce(void){for(block_t*b=head;b&&b->next;){if(b->free&&b->next->free&&(uint8_t*)b+sizeof(block_t)+b->size==(uint8_t*)b->next){b->size+=sizeof(block_t)+b->next->size;b->next=b->next->next;}else b=b->next;}}
void heap_init(void){head=0;heap_pages=0;if(grow(HEAP_INITIAL_PAGES*PAGE_SIZE-sizeof(block_t)))serial_write("AURORA_HEAP_READY\n");}
void *kmalloc(uint32_t size){if(!size||size>HEAP_MAX_PAGES*PAGE_SIZE-sizeof(block_t)-PAGE_SIZE)return 0;size=ALIGN8(size);for(;;){for(block_t*b=head;b;b=b->next)if(b->free&&b->size>=size){split(b,size);b->free=0;return (uint8_t*)b+sizeof(block_t);}if(!grow(size))return 0;}}
void kfree(void*ptr){if(!ptr)return;for(block_t*b=head;b;b=b->next)if((uint8_t*)b+sizeof(block_t)==(uint8_t*)ptr){b->free=1;coalesce();return;}}
int heap_self_test(void){
 /* Requests near UINT32_MAX must fail without wrapping ALIGN8 or allocating pages. */
 if(kmalloc(0xFFFFFFFFu)||kmalloc(0xFFFFFFF9u)||kmalloc(HEAP_MAX_PAGES*PAGE_SIZE))return 0;
 uint32_t before=pmm_free_pages();uint32_t*a=(uint32_t*)kmalloc(32),*b=(uint32_t*)kmalloc(64);if(!a||!b||a==b)return 0;*a=0xA0A0BEEF;b[0]=0x12345678;kfree(a);uint32_t*c=(uint32_t*)kmalloc(16);if(c!=(uint32_t*)a)return 0;kfree(c);kfree(b);uint8_t*big=(uint8_t*)kmalloc(20000);if(!big)return 0;big[0]=0x41;big[19999]=0x5A;if(big[0]!=0x41||big[19999]!=0x5A)return 0;kfree(big);if(pmm_free_pages()>before)return 0;serial_write("AURORA_HEAP_DYNAMIC_OK\n");return 1;}
