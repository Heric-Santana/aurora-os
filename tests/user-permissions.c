#include <aurora/paging.h>
/* The negative mapping cases must never allocate a page table. Provide a
   link-time guard for the standalone paging unit test. */
uint32_t pmm_alloc_page(void){return 0;}

static uint32_t directory[1024] __attribute__((aligned(4096)));
static uint32_t table[1024] __attribute__((aligned(4096)));
void _start(void){
 uint32_t d=(uint32_t)directory,v=0x40100000u;
 int ok=!paging_user_access(0,v,0)&&!paging_user_access(d,v,0);
 /* Regression: user address spaces must never rewrite shared kernel tables. */
 ok=ok&&!paging_map_page_in(d,0x00000000u,0x00200000u,PAGING_USER|PAGING_WRITE);
 ok=ok&&!paging_map_page_in(d,0x07fff000u,0x00200000u,PAGING_USER|PAGING_WRITE);
 ok=ok&&!paging_map_page_in(d,0x08000001u,0x00200000u,PAGING_USER|PAGING_WRITE);
 ok=ok&&!paging_map_page_in(0,0x40100000u,0x00200000u,PAGING_USER|PAGING_WRITE);

 directory[v>>22]=(uint32_t)table|7u;
 table[(v>>12)&1023u]=0x200000u|7u;
 ok=ok&&paging_user_access(d,v,0)&&paging_user_access(d,v,1);
 table[(v>>12)&1023u]&=~PAGING_WRITE;
 ok=ok&&paging_user_access(d,v,0)&&!paging_user_access(d,v,1);
 table[(v>>12)&1023u]=0x200000u|7u;
 directory[v>>22]&=~PAGING_WRITE;
 ok=ok&&paging_user_access(d,v,0)&&!paging_user_access(d,v,1);
 directory[v>>22]|=PAGING_WRITE;
 table[(v>>12)&1023u]&=~PAGING_USER;
 ok=ok&&!paging_user_access(d,v,0);
 table[(v>>12)&1023u]|=PAGING_USER;
 directory[v>>22]&=~PAGING_USER;
 ok=ok&&!paging_user_access(d,v,0);
 directory[v>>22]|=PAGING_USER;
 table[(v>>12)&1023u]&=~1u;
 ok=ok&&!paging_user_access(d,v,0);
 __asm__ volatile("int $0x80"::"a"(1),"b"(ok?0:1));
 for(;;){}
}
