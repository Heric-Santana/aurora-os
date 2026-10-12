#ifndef AURORA_TERMINAL_H
#define AURORA_TERMINAL_H
#include <stdint.h>
void terminal_init(void);
void terminal_set_color(uint8_t attribute);
int terminal_pointer(uint32_t column,uint32_t line,uint32_t enabled);
int terminal_draw(uint32_t column,uint32_t line,uint32_t attribute,const char*text,uint32_t count);
void terminal_clear(void);
void terminal_putc(char c);
void terminal_backspace(void);
int terminal_move(int32_t delta);
void terminal_write(const char *s);
void terminal_write_hex(uint32_t value);
void terminal_write_dec(uint32_t value);
#endif

