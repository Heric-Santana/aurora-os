#include <aurora/io.h>
#include <aurora/serial.h>

#define COM1 0x3F8

static int serial_transmit_empty(void) {
    return inb(COM1 + 5) & 0x20;
}

void serial_init(void) {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

void serial_write_char(char c) {
    while (!serial_transmit_empty()) {}
    outb(COM1, (unsigned char)c);
}

void serial_write(const char *str) {
    while (*str) {
        if (*str == '\n') serial_write_char('\r');
        serial_write_char(*str++);
    }
}

void serial_write_hex(unsigned int value) {
    static const char digits[]="0123456789ABCDEF";
    serial_write("0x");
    for (int shift=28; shift>=0; shift-=4) serial_write_char(digits[(value >> shift) & 0xFu]);
}
