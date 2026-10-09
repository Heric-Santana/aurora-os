#include "../fs/fat.c"
static uint8_t disk[64][512];
static int fail_read=-1,fail_write=-1;
int ata_read_sector(uint32_t lba,void*buffer){
 if((int)lba==fail_read){fail_read=-1;return 0;}
 if(lba>=64)return 0;for(uint32_t i=0;i<512;i++)((uint8_t*)buffer)[i]=disk[lba][i];return 1;
}
int ata_write_sector(uint32_t lba,const void*buffer){
 if((int)lba==fail_write){fail_write=-1;return 0;}
 if(lba>=64)return 0;for(uint32_t i=0;i<512;i++)disk[lba][i]=((const uint8_t*)buffer)[i];return 1;
}
void serial_write(const char*s){(void)s;}
void terminal_write(const char*s){(void)s;}
void terminal_putc(char c){(void)c;}
static void set_fat(uint16_t cl,uint16_t next){disk[1][cl*2]=(uint8_t)next;disk[1][cl*2+1]=(uint8_t)(next>>8);}
static uint32_t used(void){uint32_t n=0;for(uint32_t cl=2;cl<34;cl++)if(rd16(disk[1]+cl*2))n++;return n;}
static int copied(int offset){
 uint8_t*e=disk[2]+offset;if(rd32(e+28)!=1300)return 0;uint16_t c=rd16(e+26);uint32_t i=0;
 while(i<1300){if(c<2||c>=34)return 0;for(uint32_t q=0;q<512&&i<1300;q++,i++)if(disk[clba(c)][q]!=(uint8_t)(i%251))return 0;c=rd16(disk[1]+c*2);}
 return 1;
}
int main(void){
 ready=1;fat_lba=1;fats=1;sectors_per_fat=1;root_lba=2;root_sectors=1;data_lba=3;spc=1;cluster_count=32;
 entry(disk[2],"SRC.BIN",32,2,1300);entry(disk[2]+32,"DST.BIN",32,5,3);entry(disk[2]+64,"EMPTY.BIN",32,0,0);
 set_fat(2,3);set_fat(3,4);set_fat(4,0xFFFF);set_fat(5,0xFFFF);
 for(uint32_t i=0;i<1300;i++)disk[3+i/512][i%512]=(uint8_t)(i%251);
 if(!fat_copy_file("/SRC.BIN","/DST.BIN")||!copied(32)||rd16(disk[1]+10))return 1;
 if(fat_copy_file("/SRC.BIN","/./SRC.BIN")||!copied(32))return 2;
 uint32_t before=used();fail_write=6;
 if(fat_copy_file("/SRC.BIN","/DST.BIN")||used()!=before||!copied(32))return 3;
 fail_read=3;
 if(fat_copy_file("/SRC.BIN","/DST.BIN")||used()!=before||!copied(32))return 4;
 fail_write=2;
 if(fat_copy_file("/SRC.BIN","/DST.BIN")||used()!=before||!copied(32))return 5;
 if(!fat_copy_file("/SRC.BIN","/NEW.BIN")||!copied(96))return 6;
 if(!fat_copy_file("/EMPTY.BIN","/DST.BIN")||rd32(disk[2]+32+28)||rd16(disk[2]+32+26))return 7;
 if(fat_copy_file("/MISSING.BIN","/DST.BIN")||rd32(disk[2]+32+28))return 8;
 return 0;
}
