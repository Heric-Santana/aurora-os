#include <stdint.h>
#include <aurora/ata.h>
#include <aurora/bootdisk.h>
#include <aurora/io.h>
#include <aurora/terminal.h>
#include <aurora/serial.h>
#define DATA 0x1F0
#define SECC 0x1F2
#define LBA0 0x1F3
#define LBA1 0x1F4
#define LBA2 0x1F5
#define DRIVE 0x1F6
#define STATUS 0x1F7
#define CMD 0x1F7
#define ALT_STATUS 0x3F6
/* A busy host can defer emulated disk completion; keep every poll bounded. */
#define ATA_POLL_LIMIT 10000000u
static int present; static char model[41];
static void settle(void){for(uint32_t i=0;i<4;i++)(void)inb(ALT_STATUS);}
static int wait_busy(void){for(uint32_t i=0;i<ATA_POLL_LIMIT;i++)if(!(inb(STATUS)&0x80))return 1;serial_write("AURORA_ATA_BUSY_TIMEOUT\n");return 0;}
static int wait_drq(void){for(uint32_t i=0;i<ATA_POLL_LIMIT;i++){uint8_t s=inb(STATUS);if(s&0x80)continue;if(s&0x21){serial_write("AURORA_ATA_DRQ_ERROR\n");return 0;}if(s&8)return 1;}serial_write("AURORA_ATA_DRQ_TIMEOUT\n");return 0;}
static int wait_done(void){for(uint32_t i=0;i<ATA_POLL_LIMIT;i++){uint8_t s=inb(STATUS);if(s&0x80)continue;if(s&0x21){serial_write("AURORA_ATA_DONE_ERROR\n");return 0;}if(!(s&8))return 1;}serial_write("AURORA_ATA_DONE_TIMEOUT\n");return 0;}
int ata_init(void){
 if(bootdisk_present()){present=1;serial_write("AURORA_EMBEDDED_DISK_READY\n");return 1;}
 present=0;outb(DRIVE,0xA0);for(int i=0;i<4;i++)(void)inb(STATUS);
 outb(SECC,0);outb(LBA0,0);outb(LBA1,0);outb(LBA2,0);outb(CMD,0xEC);
 uint8_t s=inb(STATUS);if(!s)return 0;if(!wait_busy())return 0;
 if(inb(LBA1)||inb(LBA2))return 0;
 if(!wait_drq())return 0;
 uint16_t id[256];for(int i=0;i<256;i++)id[i]=inw(DATA);
 for(int i=0;i<20;i++){model[i*2]=(char)(id[27+i]>>8);model[i*2+1]=(char)id[27+i];}model[40]=0;
 present=1;serial_write("AURORA_ATA_READY\n");return 1;
}
int ata_present(void){return present;}
int ata_read_sector(uint32_t lba,void *buf){
 if(bootdisk_present())return bootdisk_read(lba,buf);
 if(!present||lba>0x0FFFFFFF)return 0;
 if(!wait_busy())return 0;
 outb(DRIVE,0xE0|((lba>>24)&0x0F));settle();outb(SECC,1);outb(LBA0,lba);outb(LBA1,lba>>8);outb(LBA2,lba>>16);outb(CMD,0x20);settle();
 if(!wait_drq())return 0;
 insw(DATA,buf,256);
 settle();return wait_done();
}
int ata_write_sector(uint32_t lba,const void *buf){
 if(bootdisk_present())return bootdisk_write(lba,buf);
 if(!present||lba>0x0FFFFFFF)return 0;
 if(!wait_busy())return 0;
 outb(DRIVE,0xE0|((lba>>24)&0x0F));settle();outb(SECC,1);outb(LBA0,lba);outb(LBA1,lba>>8);outb(LBA2,lba>>16);outb(CMD,0x30);settle();
 if(!wait_drq())return 0;
 outsw(DATA,buf,256);
 settle();if(!wait_done())return 0;
 outb(CMD,0xE7);
 settle();return wait_done();
}
void ata_print_info(void){if(bootdisk_present()){terminal_write("Embedded FAT16 disk in RAM; changes reset on reboot.\n");return;}terminal_write("ATA primary master: ");if(!present){terminal_write("not detected\n");return;}terminal_write(model);terminal_write("\n");}

