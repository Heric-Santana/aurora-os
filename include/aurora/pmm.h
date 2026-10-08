#ifndef AURORA_PMM_H
#define AURORA_PMM_H
#include <stdint.h>
void pmm_init(uint32_t multiboot_info);
uint32_t pmm_alloc_page(void);
void pmm_free_page(uint32_t addr);
uint32_t pmm_total_pages(void);
uint32_t pmm_free_pages(void);
void pmm_print_info(void);
#endif
