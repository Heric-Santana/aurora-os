#include <stdint.h>
#include <string.h>
#define AURORA_IO_H
static uint8_t last_command;
static uint8_t inb(uint16_t port){(void)port;return 0;}
static void outb(uint16_t port,uint8_t value){if(port==0x64)last_command=value;}
static int full;
void serial_write(const char*s){if(!strcmp(s,"AURORA_MOUSE_QUEUE_FULL\n"))full++;}
#include "../drivers/mouse.c"
static void event(uint8_t x,uint8_t buttons){mouse_receive_byte(8u|buttons);mouse_receive_byte(x);mouse_receive_byte(0);}
int main(void){
 mouse_init();if(mouse_present()||last_command!=0xAE)return 1;
 present=1;event(10,1);mouse_event_t e;
 if(mouse_peek(0)||!mouse_peek(&e)||e.dx!=10||e.dy||e.buttons!=1)return 2;
 if(!mouse_peek(&e)||e.dx!=10)return 3;
 mouse_consume();if(mouse_peek(&e))return 4;
 for(uint32_t i=0;i<31;i++)event((uint8_t)i,0);
 event(99,1);if(full!=1)return 5;
 for(int32_t i=0;i<31;i++){if(!mouse_peek(&e)||e.dx!=i||e.buttons)return 6;mouse_consume();}
 if(mouse_peek(&e))return 7;
 event(0,1);event(0,0);
 if(!mouse_peek(&e)||e.buttons!=1)return 8;
 mouse_consume();
 if(!mouse_peek(&e)||e.buttons)return 9;
 mouse_consume();
 return mouse_peek(&e)?10:0;
}
