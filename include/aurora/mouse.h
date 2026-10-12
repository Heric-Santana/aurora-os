#ifndef AURORA_MOUSE_H
#define AURORA_MOUSE_H
#include <aurora/mousedecode.h>
void mouse_init(void);
int mouse_present(void);
void mouse_receive_byte(uint8_t byte);
int mouse_peek(mouse_event_t*out);
void mouse_consume(void);
#endif
