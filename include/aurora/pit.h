#ifndef AURORA_PIT_H
#define AURORA_PIT_H
#include <stdint.h>
void pit_init(uint32_t hz);
void pit_handle_irq(void);
uint32_t pit_ticks(void);
uint32_t pit_frequency(void);
int pit_self_test(void);
#endif
