#ifndef AURORA_PAGING_H
#define AURORA_PAGING_H
#include <stdint.h>
#define PAGING_WRITE 0x002u
#define PAGING_USER  0x004u
void paging_init(void);
int paging_enabled(void);
uint32_t paging_directory_address(void);
int paging_map_page(uint32_t virt,uint32_t phys,uint32_t flags);
int paging_unmap_page(uint32_t virt);
uint32_t paging_get_physical(uint32_t virt);
int paging_self_test(void);
#endif
