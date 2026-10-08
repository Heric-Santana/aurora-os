#ifndef AURORA_PANIC_H
#define AURORA_PANIC_H
#include <stdint.h>
void kernel_panic_exception(uint32_t vector,uint32_t error,uint32_t eip,uint32_t cs,uint32_t eflags);
#endif
