#ifndef AURORA_SCHEDULER_H
#define AURORA_SCHEDULER_H
#include <stdint.h>
void scheduler_init(void);
uint32_t scheduler_tick(uint32_t esp);
uint32_t scheduler_switches(void);
int scheduler_self_test(void);
#endif
