#include <stdint.h>
#include <string.h>
#define AURORA_IO_H
static void outb(uint16_t port,uint8_t value);
static uint8_t inb(uint16_t port);
static uint16_t inw(uint16_t port);
static void insw(uint16_t port,void*buffer,uint32_t words);
static void outsw(uint16_t port,const void*buffer,uint32_t words);
#include "../drivers/ata.c"
int bootdisk_present(void){return 0;}
int bootdisk_read(uint32_t sector,void*buffer){(void)sector;(void)buffer;return 0;}
int bootdisk_write(uint32_t sector,const void*buffer){(void)sector;(void)buffer;return 0;}
static int phase,busy,flushes,invalid_order,fail_data,transfers,delays;
static int stuck_busy,missing_drq,stuck_drq,flush_error;
static const char*diagnostic;
static uint8_t inb(uint16_t port){
 if(port==0x3F6){delays++;return 0x50;}
 if(port!=STATUS)return 0;
 if(stuck_busy)return 0x80;
 if(busy){busy--;return 0x80;}
 if(phase==1)return fail_data==1?0x21:missing_drq?0x50:0x58;
 if(phase==2&&fail_data==2)return 0x21;
 if(phase==2&&stuck_drq)return 0x58;
 if(phase==3&&flush_error)return 0x21;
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
void serial_write(const char*s){diagnostic=s;}
void terminal_write(const char*s){(void)s;}
static void reset(void){present=1;phase=busy=flushes=invalid_order=fail_data=transfers=delays=0;stuck_busy=missing_drq=stuck_drq=flush_error=0;diagnostic=0;}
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
 if(!diagnostic||strcmp(diagnostic,"AURORA_ATA_DONE_ERROR\n"))return 9;
 reset();stuck_busy=1;if(ata_write_sector(0,data)||transfers||flushes||!diagnostic||strcmp(diagnostic,"AURORA_ATA_BUSY_TIMEOUT\n"))return 10;
 reset();missing_drq=1;if(ata_read_sector(0,data)||transfers||!diagnostic||strcmp(diagnostic,"AURORA_ATA_DRQ_TIMEOUT\n"))return 11;
 reset();stuck_drq=1;if(ata_write_sector(0,data)||transfers!=1||flushes||!diagnostic||strcmp(diagnostic,"AURORA_ATA_DONE_TIMEOUT\n"))return 12;
 reset();flush_error=1;if(ata_write_sector(0,data)||flushes!=1||!diagnostic||strcmp(diagnostic,"AURORA_ATA_DONE_ERROR\n"))return 13;
 reset();if(!ata_write_sector(0,data)||diagnostic)return 14;
 return 0;
}
