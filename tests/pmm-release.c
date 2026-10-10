#include "../kernel/pmm.c"
void serial_write(const char*s){(void)s;}
void terminal_write(const char*s){(void)s;}
void terminal_write_dec(uint32_t value){(void)value;}
int main(void){
 pmm_reset();
 pmm_free_page(0x200000u);if(pmm_free_pages()||pmm_alloc_page())return 1;
 for(uint32_t i=0;i<8;i++)mark_available(0x100000u+i*PAGE_SIZE);
 total=free_count;if(pmm_total_pages()!=8||pmm_free_pages()!=8)return 2;
 reserve_range(0x100000u,0x102000u);reserve_range(0x100000u,0x102000u);
 if(pmm_free_pages()!=6)return 3;
 uint32_t pages[6];for(uint32_t i=0;i<6;i++){pages[i]=pmm_alloc_page();if(pages[i]!=0x102000u+i*PAGE_SIZE)return 4;}
 if(pmm_free_pages()||pmm_alloc_page())return 5;
 pmm_free_page(pages[0]+1);pmm_free_page(0);pmm_free_page(0x100000u);
 pmm_free_page(0x200000u);pmm_free_page(IDENTITY_LIMIT);pmm_free_page(0xFFFFFFFFu);
 if(pmm_free_pages()||pmm_alloc_page())return 6;
 pmm_free_page(pages[0]);if(pmm_free_pages()!=1)return 7;
 pmm_free_page(pages[0]);if(pmm_free_pages()!=1)return 8;
 if(pmm_alloc_page()!=pages[0]||pmm_free_pages())return 9;
 for(uint32_t i=0;i<6;i++)pmm_free_page(pages[i]);
 if(pmm_free_pages()!=6||pmm_total_pages()!=8)return 10;
 for(uint32_t i=0;i<6;i++)if(pmm_alloc_page()!=pages[i])return 11;
 if(pmm_alloc_page()||pmm_free_pages())return 12;
 return 0;
}
