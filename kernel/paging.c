#include <stdint.h>
#include <aurora/paging.h>
#include <aurora/pmm.h>
#include <aurora/serial.h>
#define PAGE_PRESENT 0x001u
#define PAGE_WRITE 0x002u
#define PAGE_SIZE 4096u
#define TABLE_SPAN (4u*1024u*1024u)
static uint32_t page_directory[1024] __attribute__((aligned(4096)));
static uint32_t page_tables[32][1024] __attribute__((aligned(4096)));
static uint32_t dynamic_table_phys[1024];
static int enabled;
static uint32_t current_directory;
static void invlpg(uint32_t v){if(enabled)__asm__ volatile("invlpg (%0)"::"r"(v):"memory");}
static uint32_t* table_for(uint32_t di,int create,uint32_t flags){
 if(page_directory[di]&PAGE_PRESENT)return (uint32_t*)(page_directory[di]&0xFFFFF000u);
 if(!create)return 0;
 uint32_t phys=pmm_alloc_page();if(!phys)return 0;
 uint32_t*t=(uint32_t*)phys; /* PMM currently allocates from the 128 MiB identity window. */
 for(uint32_t i=0;i<1024;i++)t[i]=0;
 page_directory[di]=phys|PAGE_PRESENT|PAGE_WRITE|(flags&4u);dynamic_table_phys[di]=phys;
 /* The page-table page is inside the existing identity map, but the CPU may
    have cached the PDE as not-present. Reload CR3 before the caller touches
    the newly mapped virtual address. */
 if(enabled){uint32_t cr3=(uint32_t)page_directory;__asm__ volatile("mov %0, %%cr3"::"r"(cr3):"memory");}
 return t;
}
void paging_init(void){
 for(uint32_t d=0;d<1024;d++){page_directory[d]=0;dynamic_table_phys[d]=0;}
 for(uint32_t t=0;t<32;t++){for(uint32_t p=0;p<1024;p++){uint32_t phys=t*TABLE_SPAN+p*PAGE_SIZE;page_tables[t][p]=phys|PAGE_PRESENT|PAGE_WRITE;}page_directory[t]=((uint32_t)&page_tables[t][0])|PAGE_PRESENT|PAGE_WRITE;}
 uint32_t cr3=(uint32_t)page_directory;__asm__ volatile("mov %0, %%cr3"::"r"(cr3):"memory");uint32_t cr0;__asm__ volatile("mov %%cr0, %0":"=r"(cr0));cr0|=0x80000000u;__asm__ volatile("mov %0, %%cr0"::"r"(cr0):"memory");__asm__ volatile("jmp 1f\n1:");enabled=1;current_directory=(uint32_t)page_directory;serial_write("AURORA_PAGING_READY\n");
}
int paging_map_page(uint32_t virt,uint32_t phys,uint32_t flags){if((virt|phys)&0xFFFu)return 0;uint32_t di=virt>>22,ti=(virt>>12)&0x3FF;int had_table=(page_directory[di]&PAGE_PRESENT)!=0;uint32_t*t=table_for(di,1,flags);if(!t||t[ti]&PAGE_PRESENT)return 0;if((flags&PAGING_USER)&&!(page_directory[di]&PAGING_USER)){page_directory[di]|=PAGING_USER;if(enabled){uint32_t cr3=(uint32_t)page_directory;__asm__ volatile("mov %0, %%cr3"::"r"(cr3):"memory");}}t[ti]=(phys&0xFFFFF000u)|PAGE_PRESENT|(flags&0xFFFu);if(enabled){if(had_table)invlpg(virt);else{uint32_t cr3=(uint32_t)page_directory;__asm__ volatile("mov %0, %%cr3"::"r"(cr3):"memory");}}return 1;}
int paging_unmap_page(uint32_t virt){if(virt&0xFFFu)return 0;uint32_t di=virt>>22;uint32_t*t=table_for(di,0,0);if(!t)return 0;uint32_t ti=(virt>>12)&0x3FF;if(!(t[ti]&PAGE_PRESENT))return 0;t[ti]=0;invlpg(virt);if(dynamic_table_phys[di]){int empty=1;for(uint32_t i=0;i<1024;i++)if(t[i]&PAGE_PRESENT){empty=0;break;}if(empty){uint32_t phys=dynamic_table_phys[di];page_directory[di]=0;dynamic_table_phys[di]=0;if(enabled){uint32_t cr3=(uint32_t)page_directory;__asm__ volatile("mov %0, %%cr3"::"r"(cr3):"memory");}pmm_free_page(phys);}}return 1;}
uint32_t paging_get_physical(uint32_t virt){uint32_t*t=table_for(virt>>22,0,0);if(!t)return 0;uint32_t e=t[(virt>>12)&0x3FF];if(!(e&PAGE_PRESENT))return 0;return (e&0xFFFFF000u)|(virt&0xFFFu);}
int paging_self_test(void){uint32_t phys=pmm_alloc_page(),virt=0x40400000u;if(!phys)return 0;if(!paging_map_page(virt,phys,PAGE_WRITE)){pmm_free_page(phys);return 0;}volatile uint32_t*p=(volatile uint32_t*)virt;*p=0x41555241u;int ok=(*p==0x41555241u)&&(paging_get_physical(virt)==phys);if(!paging_unmap_page(virt))ok=0;if(paging_get_physical(virt)!=0)ok=0;pmm_free_page(phys);if(ok)serial_write("AURORA_PAGING_DYNAMIC_OK\n");else serial_write("AURORA_PAGING_DYNAMIC_FAIL\n");return ok;}
int paging_enabled(void){return enabled;}uint32_t paging_directory_address(void){return (uint32_t)page_directory;}

uint32_t paging_current_address_space(void){return current_directory?current_directory:(uint32_t)page_directory;}
void paging_switch_address_space(uint32_t directory){if(!directory)directory=(uint32_t)page_directory;if(directory==paging_current_address_space())return;__asm__ volatile("mov %0, %%cr3"::"r"(directory):"memory");current_directory=directory;}
uint32_t paging_create_address_space(void){
 uint32_t phys=pmm_alloc_page();if(!phys)return 0;uint32_t*d=(uint32_t*)phys;
 for(uint32_t i=0;i<1024;i++)d[i]=0;
 /* Kernel identity window is shared supervisor-only. User mappings are private. */
 for(uint32_t i=0;i<32;i++)d[i]=page_directory[i]&~PAGING_USER;
 return phys;
}
static uint32_t* space_table(uint32_t directory,uint32_t di,int create,uint32_t flags){
 uint32_t*d=(uint32_t*)directory;if(d[di]&PAGE_PRESENT)return(uint32_t*)(d[di]&0xFFFFF000u);
 if(!create)return 0;uint32_t phys=pmm_alloc_page();if(!phys)return 0;uint32_t*t=(uint32_t*)phys;
 for(uint32_t i=0;i<1024;i++)t[i]=0;d[di]=phys|PAGE_PRESENT|PAGE_WRITE|(flags&PAGING_USER);return t;
}
int paging_map_page_in(uint32_t directory,uint32_t virt,uint32_t phys,uint32_t flags){
 /* The first 128 MiB shares supervisor-only kernel page tables. Never mutate them through a process mapping. */
 if(!directory||virt<0x08000000u||((virt|phys)&0xFFFu))return 0;uint32_t di=virt>>22,ti=(virt>>12)&0x3FFu;uint32_t*t=space_table(directory,di,1,flags);
 if(!t||(t[ti]&PAGE_PRESENT))return 0;if((flags&PAGING_USER)&&!(((uint32_t*)directory)[di]&PAGING_USER))((uint32_t*)directory)[di]|=PAGING_USER;
 t[ti]=(phys&0xFFFFF000u)|PAGE_PRESENT|(flags&0xFFFu);return 1;
}
uint32_t paging_get_physical_in(uint32_t directory,uint32_t virt){
 if(!directory)return 0;uint32_t*d=(uint32_t*)directory;if(!(d[virt>>22]&PAGE_PRESENT))return 0;uint32_t*t=(uint32_t*)(d[virt>>22]&0xFFFFF000u);
 uint32_t e=t[(virt>>12)&0x3FFu];if(!(e&PAGE_PRESENT))return 0;return(e&0xFFFFF000u)|(virt&0xFFFu);
}

void paging_destroy_address_space(uint32_t directory){
 if(!directory||directory==(uint32_t)page_directory)return;
 uint32_t*d=(uint32_t*)directory;
 for(uint32_t di=32;di<1024;di++){
  if(!(d[di]&PAGE_PRESENT))continue;
  uint32_t*t=(uint32_t*)(d[di]&0xFFFFF000u);
  for(uint32_t ti=0;ti<1024;ti++)if(t[ti]&PAGE_PRESENT){pmm_free_page(t[ti]&0xFFFFF000u);t[ti]=0;}
  pmm_free_page(d[di]&0xFFFFF000u);d[di]=0;
 }
 pmm_free_page(directory);
 serial_write("AURORA_ADDRESS_SPACE_FREED\n");
}

/* Check both levels: a present mapping alone is not a user-copy permission. */
int paging_user_access(uint32_t directory,uint32_t virt,int write){
 if(!directory)return 0;
 uint32_t required=PAGE_PRESENT|PAGING_USER|(write?PAGING_WRITE:0u);
 uint32_t*d=(uint32_t*)directory,entry=d[virt>>22];
 if((entry&required)!=required)return 0;
 uint32_t*t=(uint32_t*)(entry&0xFFFFF000u);
 return (t[(virt>>12)&0x3FFu]&required)==required;
}
