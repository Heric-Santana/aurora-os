#ifndef AURORA_SERIAL_H
#define AURORA_SERIAL_H

void serial_init(void);
void serial_write_char(char c);
void serial_write(const char *str);
void serial_write_hex(unsigned int value);

#endif
