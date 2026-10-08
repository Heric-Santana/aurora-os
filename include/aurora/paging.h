#ifndef AURORA_PAGING_H
#define AURORA_PAGING_H
#include <stdint.h>
void paging_init(void);
int paging_enabled(void);
uint32_t paging_directory_address(void);
#endif
