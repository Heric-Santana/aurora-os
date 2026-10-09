#include "../fs/fat.c"
static uint8_t root[512],docs[512],nest[512];
int ata_read_sector(uint32_t lba,void*buffer){
 uint8_t*src=lba==100?root:lba==200?docs:lba==201?nest:0;
 if(!src)return 0;for(uint32_t i=0;i<512;i++)((uint8_t*)buffer)[i]=src[i];return 1;
}
void serial_write(const char*s){(void)s;}
void terminal_write(const char*s){(void)s;}
void terminal_putc(char c){(void)c;}
static int cwd_is(const char*want){char p[128];if(!fat_getcwd_text(p,sizeof(p)))return 0;uint32_t i=0;while(p[i]&&p[i]==want[i])i++;return p[i]==want[i];}
int main(void){
 ready=1;root_lba=100;root_sectors=1;data_lba=200;spc=1;
 entry(root,"DOCS",16,2,0);entry(docs,"NEST",16,3,0);entry(nest,"NOTE.TXT",32,0,0);
 if(!fat_cd("/docs/nest")||!cwd_is("/docs/nest"))return 1;
 if(fat_cd("/docs/absent")||!cwd_is("/docs/nest"))return 2;
 if(fat_cd("/docs/nest/NOTE.TXT")||!cwd_is("/docs/nest"))return 3;
 if(!fat_cd("./../nest//")||!cwd_is("/docs/nest"))return 4;
 if(!fat_cd("../../")||!cwd_is("/"))return 5;
 if(!fat_cd("docs/nest")||!cwd_is("/docs/nest"))return 6;
 if(fat_cd("/docs/abcdefghijklm")||!cwd_is("/docs/nest"))return 7;
 if(fat_cd("")||!cwd_is("/docs/nest"))return 8;
 if(!fat_cd("////")||!cwd_is("/"))return 9;
 if(!fat_cd("..")||!cwd_is("/"))return 10;
 if(fat_cd(0)||!cwd_is("/"))return 11;
 aurora_file_info_t info;
 if(!fat_stat("/",&info)||info.type!=2||info.size)return 12;
 if(!fat_stat("/docs/nest",&info)||info.type!=2)return 13;
 if(!fat_stat("/docs/nest/NOTE.TXT",&info)||info.type!=1||info.size)return 14;
 if(fat_stat("/docs/absent",&info))return 15;
 return 0;
}
