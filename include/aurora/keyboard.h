#ifndef AURORA_KEYBOARD_H
#define AURORA_KEYBOARD_H
void keyboard_init(void);
void keyboard_handle_irq(void);
int keyboard_read_char(char *out);
void keyboard_set_user_console(int enabled);
#endif
