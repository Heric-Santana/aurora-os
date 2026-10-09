#ifndef AURORA_PAGING_H
#define AURORA_PAGING_H
#include <stdint.h>
#define PAGING_WRITE 0x002u
#define PAGING_USER  0x004u
void paging_init(void);
int paging_enabled(void);
uint32_t paging_directory_address(void);
uint32_t paging_create_address_space(void);
void paging_switch_address_space(uint32_t directory);
uint32_t paging_current_address_space(void);
int paging_map_page_in(uint32_t directory,uint32_t virt,uint32_t phys,uint32_t flags);
uint32_t paging_get_physical_in(uint32_t directory,uint32_t virt);
int paging_user_access(uint32_t directory,uint32_t virt,int write);
void paging_destroy_address_space(uint32_t directory);
int paging_map_page(uint32_t virt,uint32_t phys,uint32_t flags);
int paging_unmap_page(uint32_t virt);
uint32_t paging_get_physical(uint32_t virt);
int paging_self_test(void);
#endif
