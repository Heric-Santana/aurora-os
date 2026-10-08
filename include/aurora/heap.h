#ifndef AURORA_HEAP_H
#define AURORA_HEAP_H
#include <stdint.h>
void heap_init(void);
void *kmalloc(uint32_t size);
void kfree(void *ptr);
int heap_self_test(void);
#endif
