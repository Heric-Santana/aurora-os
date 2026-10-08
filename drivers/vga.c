#include <stdint.h>
#include <stddef.h>
#include <aurora/terminal.h>

static volatile uint16_t *const VGA = (uint16_t*)0xB8000;
static size_t row, col;
static uint8_t color = 0x0F;

static void putc(char c) {
    if (c == '\n') { col = 0; if (++row >= 25) row = 0; return; }
    VGA[row * 80 + col] = ((uint16_t)color << 8) | (uint8_t)c;
    if (++col >= 80) { col = 0; if (++row >= 25) row = 0; }
}

void terminal_init(void) {
    row = col = 0;
    for (size_t i = 0; i < 80 * 25; ++i) VGA[i] = ((uint16_t)color << 8) | ' ';
}

void terminal_write(const char *s) { while (*s) putc(*s++); }

void terminal_write_hex(uint32_t v) {
    static const char h[] = "0123456789ABCDEF";
    terminal_write("0x");
    for (int i = 7; i >= 0; --i) putc(h[(v >> (i * 4)) & 0xF]);
}

void terminal_write_dec(uint32_t v) {
    char b[11]; int i = 0;
    if (!v) { putc('0'); return; }
    while (v) { b[i++] = '0' + (v % 10); v /= 10; }
    while (i) putc(b[--i]);
}
