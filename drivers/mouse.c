#include <aurora/mouse.h>
#include <aurora/io.h>
#include <aurora/serial.h>
#define MOUSE_QUEUE_SIZE 32u
static mouse_decoder_t decoder;
static mouse_event_t queue[MOUSE_QUEUE_SIZE];
static volatile uint32_t read_index,write_index;
static int present;
static int input_ready(void){for(uint32_t i=0;i<100000u;i++)if(!(inb(0x64)&2u))return 1;return 0;}
static int controller(uint8_t command){if(!input_ready())return 0;outb(0x64,command);return 1;}
static int data(uint8_t value){if(!input_ready())return 0;outb(0x60,value);return 1;}
static int reply(uint8_t*out,int auxiliary){
 for(uint32_t i=0;i<100000u;i++){
  uint8_t status=inb(0x64);if(!(status&1u))continue;
  uint8_t byte=inb(0x60);if(((status&0x20u)!=0)==auxiliary){*out=byte;return 1;}
 }
 return 0;
}
static int command(uint8_t value){
 for(uint32_t retry=0;retry<3u;retry++){
  uint8_t ack;if(!controller(0xD4)||!data(value)||!reply(&ack,1))return 0;
  if(ack==0xFA)return 1;
  if(ack!=0xFE)return 0;
 }
 return 0;
}
void mouse_init(void){
 present=0;decoder=(mouse_decoder_t){0};read_index=write_index=0;
 uint8_t config;
 /* Configure before interrupts start, with keyboard delivery temporarily stopped. */
 int ok=controller(0xAD)&&controller(0xA8)&&controller(0x20)&&reply(&config,0);
 if(ok){config=(uint8_t)((config|3u)&~0x30u);ok=controller(0x60)&&data(config)&&command(0xF6)&&command(0xF4);}
 (void)controller(0xAE);present=ok;
 serial_write(ok?"AURORA_MOUSE_READY\n":"AURORA_MOUSE_UNAVAILABLE\n");
}
int mouse_present(void){return present;}
void mouse_receive_byte(uint8_t byte){
 mouse_event_t event;if(!present||!mouse_decode(&decoder,byte,&event))return;
 uint32_t next=(write_index+1u)%MOUSE_QUEUE_SIZE;
 if(next==read_index){serial_write("AURORA_MOUSE_QUEUE_FULL\n");return;}
 queue[write_index]=event;write_index=next;serial_write("AURORA_MOUSE_PACKET_OK\n");
}
int mouse_peek(mouse_event_t*out){if(!out||read_index==write_index)return 0;*out=queue[read_index];return 1;}
void mouse_consume(void){if(read_index!=write_index)read_index=(read_index+1u)%MOUSE_QUEUE_SIZE;}
