#ifndef AURORA_TERMINAL_H
#define AURORA_TERMINAL_H
#include <stdint.h>
void terminal_init(void);
void terminal_clear(void);
void terminal_putc(char c);
void terminal_backspace(void);
void terminal_write(const char *s);
void terminal_write_hex(uint32_t value);
void terminal_write_dec(uint32_t value);
#endif
