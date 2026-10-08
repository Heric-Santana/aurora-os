#include <stdint.h>
#include <aurora/fat.h>
#include <aurora/ata.h>
#include <aurora/terminal.h>
#include <aurora/serial.h>

static uint32_t part_lba,fat_lba,root_lba,data_lba;
static uint16_t root_entries,sectors_per_fat;
static uint8_t spc,fats;
static uint32_t root_sectors;
static uint16_t cwd_cluster;
static char cwd_name[13]="/";
static int ready;

static uint16_t rd16(const uint8_t*p){return (uint16_t)p[0]|((uint16_t)p[1]<<8);}
static uint32_t rd32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void copy_name(char*d,const char*s){int i=0;while(s[i]&&i<11){d[i]=s[i];i++;}d[i]=0;}
static char upper(char c){return c>='a'&&c<='z'?(char)(c-32):c;}
static void to83(const char*n,char out[11]){for(int i=0;i<11;i++)out[i]=' ';int p=0,e=8;while(*n&&*n!='.'&&p<8)out[p++]=upper(*n++);if(*n=='.')n++;while(*n&&e<11)out[e++]=upper(*n++);}
static int eq11(const uint8_t*a,const char*b){for(int i=0;i<11;i++)if(a[i]!=(uint8_t)b[i])return 0;return 1;}
static void print_name(const uint8_t*e){for(int i=0;i<8&&e[i]!=' ';i++)terminal_putc((char)e[i]);if(e[8]!=' '){terminal_putc('.');for(int i=8;i<11&&e[i]!=' ';i++)terminal_putc((char)e[i]);}}
static uint16_t next_cluster(uint16_t c){uint8_t s[512];uint32_t o=(uint32_t)c*2;if(!ata_read_sector(fat_lba+o/512,s))return 0xFFFF;return rd16(&s[o%512]);}
static int scan_sector(uint32_t lba,const char*want,uint8_t*out){
 uint8_t s[512];if(!ata_read_sector(lba,s))return -1;
 for(int o=0;o<512;o+=32){uint8_t*e=&s[o];if(e[0]==0)return 0;if(e[0]==0xE5||e[11]==0x0F||(e[11]&0x08))continue;if(!want){print_name(e);if(e[11]&0x10)terminal_write("/");terminal_write("\n");continue;}if(eq11(e,want)){for(int i=0;i<32;i++)out[i]=e[i];return 1;}}
 return 2;
}
static int find_entry(const char*name,uint8_t*out){
 char want[11];to83(name,want);
 if(!cwd_cluster){for(uint32_t n=0;n<root_sectors;n++){int r=scan_sector(root_lba+n,want,out);if(r<=1)return r;}return 0;}
 uint16_t c=cwd_cluster;while(c>=2&&c<0xFFF8){for(uint8_t q=0;q<spc;q++){int r=scan_sector(data_lba+(uint32_t)(c-2)*spc+q,want,out);if(r<=1)return r;}c=next_cluster(c);}return 0;
}
int fat_init(void){
 uint8_t s[512];ready=0;if(!ata_read_sector(0,s)||s[510]!=0x55||s[511]!=0xAA)return 0;
 part_lba=rd32(&s[454]);if(!part_lba||!ata_read_sector(part_lba,s))return 0;
 uint16_t bps=rd16(&s[11]),reserved=rd16(&s[14]);spc=s[13];fats=s[16];root_entries=rd16(&s[17]);sectors_per_fat=rd16(&s[22]);
 if(bps!=512||!spc||!fats||!sectors_per_fat||!root_entries)return 0;
 root_sectors=((uint32_t)root_entries*32+511)/512;fat_lba=part_lba+reserved;root_lba=fat_lba+(uint32_t)fats*sectors_per_fat;data_lba=root_lba+root_sectors;
 cwd_cluster=0;cwd_name[0]='/';cwd_name[1]=0;ready=1;serial_write("AURORA_FAT16_READY\n");return 1;
}
int fat_list_root(void){
 if(!ready&&!fat_init())return 0;int shown=0;
 if(!cwd_cluster){for(uint32_t n=0;n<root_sectors;n++){int r=scan_sector(root_lba+n,0,0);if(r<0)return 0;shown=1;if(r==0)break;}}
 else{uint16_t c=cwd_cluster;while(c>=2&&c<0xFFF8){for(uint8_t q=0;q<spc;q++){int r=scan_sector(data_lba+(uint32_t)(c-2)*spc+q,0,0);if(r<0)return 0;shown=1;if(r==0){c=0xFFFF;break;}}if(c<0xFFF8)c=next_cluster(c);}}
 if(shown)serial_write("AURORA_CMD_LS_OK\n");return shown;
}
int fat_cat(const char*name){
 if(!ready&&!fat_init())return 0;uint8_t e[32],s[512];if(find_entry(name,e)!=1||(e[11]&0x10))return 0;
 uint16_t c=rd16(&e[26]);uint32_t left=rd32(&e[28]);while(c>=2&&c<0xFFF8&&left){uint32_t first=data_lba+(uint32_t)(c-2)*spc;for(uint8_t q=0;q<spc&&left;q++){if(!ata_read_sector(first+q,s))return 0;uint32_t take=left>512?512:left;for(uint32_t i=0;i<take;i++)terminal_putc((char)s[i]);left-=take;}c=next_cluster(c);}terminal_write("\n");serial_write("AURORA_CMD_CAT_OK\n");return 1;
}
int fat_cd(const char*name){
 if(!ready&&!fat_init())return 0;if(name[0]=='/'&&!name[1]){cwd_cluster=0;copy_name(cwd_name,"/");serial_write("AURORA_CMD_CD_OK\n");return 1;}
 if(name[0]=='.'&&name[1]=='.'&&!name[2]){cwd_cluster=0;copy_name(cwd_name,"/");serial_write("AURORA_CMD_CD_OK\n");return 1;}
 uint8_t e[32];if(find_entry(name,e)!=1||!(e[11]&0x10))return 0;cwd_cluster=rd16(&e[26]);copy_name(cwd_name,name);serial_write("AURORA_CMD_CD_OK\n");return 1;
}
void fat_pwd(void){terminal_write("/");if(cwd_cluster)terminal_write(cwd_name);terminal_write("\n");serial_write("AURORA_CMD_PWD_OK\n");}
int fat_read_root_file(const char*name){return fat_cat(name);}
