#include <stdint.h>
#include <aurora/io.h>
#include <aurora/keyboard.h>
#include <aurora/shell.h>
#include <aurora/serial.h>
#include <aurora/keydecode.h>
#include <aurora/mouse.h>

static volatile char queue[128]; static volatile uint32_t qread,qwrite; static volatile int user_console;
static keyboard_decoder_t decoder;

static int wait_input_clear(void){
 for(uint32_t i=0;i<1000000;i++) if(!(inb(0x64)&0x02)) return 1;
 return 0;
}
static int wait_output_full(void){
 for(uint32_t i=0;i<1000000;i++) if(inb(0x64)&0x01) return 1;
 return 0;
}

void keyboard_init(void){
 while(inb(0x64)&1)(void)inb(0x60);

 /* Enable the first PS/2 port and explicitly enable its IRQ in the controller. */
 if(wait_input_clear()) outb(0x64,0xAE);
 if(wait_input_clear()) outb(0x64,0x20);
 if(wait_output_full()){
   uint8_t config=inb(0x60);
   config|=0x01;
   config&=(uint8_t)~0x10;
   if(wait_input_clear()) outb(0x64,0x60);
   if(wait_input_clear()) outb(0x60,config);
 }
 serial_write("AURORA_KEYBOARD_READY\n");
}

int keyboard_read_char(char*out){if(!out||qread==qwrite)return 0;*out=queue[qread];qread=(qread+1u)%128u;return 1;}
void keyboard_set_user_console(int enabled){user_console=enabled?1:0;if(!user_console)qread=qwrite;}
void keyboard_handle_irq(void){
 uint8_t status=inb(0x64);if(!(status&1u))return;
 uint8_t byte=inb(0x60);if(status&0x20u){mouse_receive_byte(byte);return;}
 char ch=keyboard_decode(&decoder,byte);
 if(ch){
   serial_write("AURORA_KEY_DOWN\n");
   if(user_console){uint32_t n=(qwrite+1u)%128u;if(n!=qread){queue[qwrite]=ch;qwrite=n;}}
   else shell_input(ch);
 }
}

