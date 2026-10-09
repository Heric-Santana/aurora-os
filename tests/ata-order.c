#include <stdint.h>
#define AURORA_IO_H
static void outb(uint16_t port,uint8_t value);
static uint8_t inb(uint16_t port);
static uint16_t inw(uint16_t port);
static void insw(uint16_t port,void*buffer,uint32_t words);
static void outsw(uint16_t port,const void*buffer,uint32_t words);
#include "../drivers/ata.c"
static int phase,busy,flushes,invalid_order,fail_data,transfers,delays;
static uint8_t inb(uint16_t port){
 if(port==0x3F6){delays++;return 0x50;}
 if(port!=STATUS)return 0;
 if(busy){busy--;return 0x80;}
 if(phase==1)return fail_data==1?0x21:0x58;
 if(phase==2&&fail_data==2)return 0x21;
 return 0x50;
}
static void outb(uint16_t port,uint8_t value){
 if(port!=CMD)return;
 if(value==0x20||value==0x30){phase=1;busy=2;}
 if(value==0xE7){if(busy||phase!=2)invalid_order=1;flushes++;phase=3;busy=2;}
}
static uint16_t inw(uint16_t port){(void)port;return 0;}
static void insw(uint16_t port,void*buffer,uint32_t words){(void)buffer;if(port!=DATA||words!=256)invalid_order=1;transfers++;phase=2;busy=2;}
static void outsw(uint16_t port,const void*buffer,uint32_t words){(void)buffer;if(port!=DATA||words!=256)invalid_order=1;transfers++;phase=2;busy=2;}
void serial_write(const char*s){(void)s;}
void terminal_write(const char*s){(void)s;}
static void reset(void){present=1;phase=busy=flushes=invalid_order=fail_data=transfers=delays=0;}
int main(void){
 uint8_t data[512];reset();
 if(!ata_write_sector(10,data)||invalid_order||flushes!=1||transfers!=1||busy)return 1;
 reset();if(!ata_read_sector(10,data)||invalid_order||transfers!=1||busy)return 2;
 reset();fail_data=1;if(ata_write_sector(10,data)||flushes||transfers)return 3;
 reset();fail_data=1;if(ata_read_sector(10,data)||transfers)return 4;
 reset();if(ata_read_sector(0x10000000u,data)||transfers)return 5;
 reset();present=0;if(ata_write_sector(0,data)||transfers)return 6;
 reset();fail_data=2;if(ata_write_sector(0,data)||flushes||transfers!=1)return 7;
 reset();fail_data=2;if(ata_read_sector(0,data)||transfers!=1)return 8;
 return 0;
}
