#ifndef AURORA_SYSTEM_H
#define AURORA_SYSTEM_H
#include <stdint.h>
void system_init(uint32_t multiboot_info);
void system_print_cpuinfo(void);
void system_print_meminfo(void);
#endif
