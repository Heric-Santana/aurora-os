#include <stdint.h>
#include <aurora/io.h>
#include <aurora/keyboard.h>
#include <aurora/shell.h>
#include <aurora/serial.h>

static volatile char queue[128]; static volatile uint32_t qread,qwrite; static volatile int user_console;
static const char keymap[128]={
 [0x02]='1',[0x03]='2',[0x04]='3',[0x05]='4',[0x06]='5',[0x07]='6',[0x08]='7',[0x09]='8',[0x0A]='9',[0x0B]='0',
 [0x0C]='-',[0x0D]='=',[0x0E]='\b',[0x0F]='\t',[0x10]='q',[0x11]='w',[0x12]='e',[0x13]='r',[0x14]='t',[0x15]='y',[0x16]='u',[0x17]='i',[0x18]='o',[0x19]='p',[0x1A]='[',[0x1B]=']',[0x1C]='\n',
 [0x1E]='a',[0x1F]='s',[0x20]='d',[0x21]='f',[0x22]='g',[0x23]='h',[0x24]='j',[0x25]='k',[0x26]='l',[0x27]=';',
 [0x2B]='\\',[0x2C]='z',[0x2D]='x',[0x2E]='c',[0x2F]='v',[0x30]='b',[0x31]='n',[0x32]='m',[0x33]=',',[0x34]='.',[0x35]='/',[0x39]=' '
};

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
 uint8_t s=inb(0x60);
 if(s&0x80)return;
 if(s<128&&keymap[s]){
   serial_write("AURORA_KEY_DOWN\n");
   char ch=keymap[s];
   if(user_console){uint32_t n=(qwrite+1u)%128u;if(n!=qread){queue[qwrite]=ch;qwrite=n;}}
   else shell_input(ch);
 }
}
