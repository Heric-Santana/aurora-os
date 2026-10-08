#include <stdint.h>
#include <aurora/fat.h>
#include <aurora/ata.h>
#include <aurora/terminal.h>
#include <aurora/serial.h>

static uint32_t part_lba,fat_lba,root_lba,data_lba;
static uint16_t bps,root_entries,sectors_per_fat;
static uint8_t spc,fats;
static uint32_t root_sectors;
static int ready;

static uint16_t rd16(const uint8_t*p){return (uint16_t)p[0]|((uint16_t)p[1]<<8);}
static uint32_t rd32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int eq11(const uint8_t *a,const char *b){for(int i=0;i<11;i++)if(a[i]!=(uint8_t)b[i])return 0;return 1;}
static void print_name(const uint8_t *e){
 for(int i=0;i<8&&e[i]!=' ';i++)terminal_putc((char)e[i]);
 if(e[8]!=' '){terminal_putc('.');for(int i=8;i<11&&e[i]!=' ';i++)terminal_putc((char)e[i]);}
}
int fat_init(void){
 uint8_t s[512];ready=0;if(!ata_read_sector(0,s))return 0;
 if(s[510]!=0x55||s[511]!=0xAA)return 0;
 part_lba=rd32(&s[446+8]);if(!part_lba){serial_write("AURORA_FAT_FAIL_MBR\n");return 0;}
 if(!ata_read_sector(part_lba,s)){serial_write("AURORA_FAT_FAIL_BOOT_READ\n");return 0;}
 bps=rd16(&s[11]);spc=s[13];uint16_t reserved=rd16(&s[14]);fats=s[16];root_entries=rd16(&s[17]);sectors_per_fat=rd16(&s[22]);
 if(bps!=512||!spc||!fats||!sectors_per_fat||!root_entries){serial_write("AURORA_FAT_FAIL_BPB\n");return 0;}
 root_sectors=((uint32_t)root_entries*32u+511u)/512u;
 fat_lba=part_lba+reserved;root_lba=fat_lba+(uint32_t)fats*sectors_per_fat;data_lba=root_lba+root_sectors;
 ready=1;serial_write("AURORA_FAT16_READY\n");return 1;
}
int fat_list_root(void){
 if(!ready&&!fat_init())return 0;uint8_t s[512];int shown=0;
 for(uint32_t n=0;n<root_sectors;n++){if(!ata_read_sector(root_lba+n,s))return 0;
  for(int o=0;o<512;o+=32){uint8_t *e=&s[o];if(e[0]==0){if(shown)serial_write("AURORA_CMD_LS_OK\n");return shown?1:0;}if(e[0]==0xE5||e[11]==0x0F||(e[11]&0x08))continue;
   print_name(e);if(e[11]&0x10)terminal_write("/");terminal_write("\n");shown=1;
  }}
 if(shown){serial_write("AURORA_CMD_LS_OK\n");}
 return shown;
}
int fat_read_root_file(const char *name){
 if(!ready&&!fat_init())return 0;uint8_t s[512],fat[512];
 for(uint32_t n=0;n<root_sectors;n++){if(!ata_read_sector(root_lba+n,s))return 0;
  for(int o=0;o<512;o+=32){uint8_t *e=&s[o];if(e[0]==0)return 0;if(e[0]==0xE5||e[11]==0x0F||(e[11]&0x18))continue;if(!eq11(e,name))continue;
   uint16_t cluster=rd16(&e[26]);uint32_t left=rd32(&e[28]);
   while(cluster>=2&&cluster<0xFFF8&&left){uint32_t first=data_lba+(uint32_t)(cluster-2)*spc;
    for(uint8_t q=0;q<spc&&left;q++){if(!ata_read_sector(first+q,s))return 0;uint32_t take=left>512?512:left;for(uint32_t i=0;i<take;i++)terminal_putc((char)s[i]);left-=take;}
    uint32_t fo=(uint32_t)cluster*2,fl=fat_lba+fo/512;if(!ata_read_sector(fl,fat))return 0;cluster=rd16(&fat[fo%512]);
   }terminal_write("\n");serial_write("AURORA_CMD_CAT_OK\n");return 1;
  }}return 0;
}
