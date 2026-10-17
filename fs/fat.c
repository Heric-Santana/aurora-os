#include <stdint.h>
#include <aurora/fat.h>
#include <aurora/ata.h>
#include <aurora/terminal.h>
#include <aurora/serial.h>
#define MAX_PATH_DEPTH FAT_PATH_DEPTH
static uint32_t part_lba,fat_lba,root_lba,data_lba,root_sectors,total_sectors,data_sectors,cluster_count;
static uint16_t root_entries,sectors_per_fat,cwd_cluster,cwd_stack[MAX_PATH_DEPTH]; static uint8_t spc,fats,cwd_depth; static int ready;
static char cwd_names[MAX_PATH_DEPTH][13];
static void save_cwd(fat_cwd_t*out);
static void restore_cwd(const fat_cwd_t*in);
static uint16_t rd16(const uint8_t*p){return p[0]|((uint16_t)p[1]<<8);} static uint32_t rd32(const uint8_t*p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static char upper(char c){return c>='a'&&c<='z'?c-32:c;} static void to83(const char*n,char o[11]){for(int i=0;i<11;i++)o[i]=' ';int p=0,e=8;while(*n&&*n!='.'&&*n!='/'&&p<8)o[p++]=upper(*n++);if(*n=='.')n++;while(*n&&*n!='/'&&e<11)o[e++]=upper(*n++);}
static int eq11(const uint8_t*a,const char*b){for(int i=0;i<11;i++)if(a[i]!=(uint8_t)b[i])return 0;return 1;} static void cp(char*d,const char*s){int i=0;while(s[i]&&s[i]!='/'&&i<12){d[i]=s[i];i++;}d[i]=0;}
static uint32_t clba(uint16_t c){return data_lba+(uint32_t)(c-2)*spc;}
static uint16_t next_cluster(uint16_t c){uint8_t s[512];uint32_t o=(uint32_t)c*2;if(!ata_read_sector(fat_lba+o/512,s))return 0xFFFF;return rd16(s+o%512);}
static int fat_set(uint16_t c,uint16_t v){uint8_t s[512];uint32_t o=(uint32_t)c*2;for(uint8_t n=0;n<fats;n++){uint32_t l=fat_lba+(uint32_t)n*sectors_per_fat+o/512;if(!ata_read_sector(l,s))return 0;s[o%512]=v;s[o%512+1]=v>>8;if(!ata_write_sector(l,s))return 0;}return 1;}
static uint16_t alloc_cluster(void){uint8_t z[512];for(uint32_t x=2;x<cluster_count+2&&x<0xFFF0;x++)if(next_cluster((uint16_t)x)==0){if(!fat_set(x,0xFFFF))return 0;for(int i=0;i<512;i++)z[i]=0;for(uint8_t q=0;q<spc;q++)if(!ata_write_sector(clba(x)+q,z)){fat_set((uint16_t)x,0);return 0;}return x;}return 0;}
static void free_chain(uint16_t c){while(c>=2&&c<0xFFF8){uint16_t n=next_cluster(c);fat_set(c,0);c=n;}}
static void print_name(const uint8_t*e){for(int i=0;i<8&&e[i]!=' ';i++)terminal_putc(e[i]);if(e[8]!=' '){terminal_putc('.');for(int i=8;i<11&&e[i]!=' ';i++)terminal_putc(e[i]);}}
static int scan(uint16_t dir,const char*name,uint8_t*out,uint32_t*olba,int*ooff){char want[11];if(name)to83(name,want);uint8_t s[512];uint32_t sectors=dir?spc:root_sectors;uint16_t c=dir;for(;;){uint32_t base=dir?clba(c):root_lba;for(uint32_t q=0;q<sectors;q++){if(!ata_read_sector(base+q,s))return -1;for(int o=0;o<512;o+=32){uint8_t*e=s+o;if(e[0]==0)return 0;if(e[0]==0xE5||e[11]==0x0F||(e[11]&8))continue;if(!name){print_name(e);if(e[11]&16)terminal_write("/");terminal_write("\n");continue;}if(eq11(e,want)){if(out)for(int i=0;i<32;i++)out[i]=e[i];if(olba)*olba=base+q;if(ooff)*ooff=o;return 1;}}}if(!dir)break;c=next_cluster(c);if(c<2||c>=0xFFF8)break;}return name?0:1;}
static int free_slot(uint16_t dir,uint32_t*l,int*off){uint8_t s[512];uint32_t sectors=dir?spc:root_sectors;uint16_t c=dir,last=dir;for(;;){uint32_t base=dir?clba(c):root_lba;for(uint32_t q=0;q<sectors;q++){if(!ata_read_sector(base+q,s))return 0;for(int o=0;o<512;o+=32)if(s[o]==0||s[o]==0xE5){*l=base+q;*off=o;return 1;}}if(!dir)break;last=c;c=next_cluster(c);if(c<2||c>=0xFFF8)break;}if(dir){uint16_t n=alloc_cluster();if(!n||!fat_set(last,n))return 0;*l=clba(n);*off=0;return 1;}return 0;}
static void entry(uint8_t*e,const char*n,uint8_t a,uint16_t c,uint32_t z){char x[11];if(n[0]=='.'&&!n[1]){for(int i=0;i<11;i++)x[i]=' ';x[0]='.';}else if(n[0]=='.'&&n[1]=='.'&&!n[2]){for(int i=0;i<11;i++)x[i]=' ';x[0]='.';x[1]='.';}else to83(n,x);for(int i=0;i<32;i++)e[i]=0;for(int i=0;i<11;i++)e[i]=x[i];e[11]=a;e[26]=c;e[27]=c>>8;e[28]=z;e[29]=z>>8;e[30]=z>>16;e[31]=z>>24;}
static int resolve_dir(const char*path,uint16_t*dir,const char**leaf){uint16_t d=(path[0]=='/')?0:cwd_cluster;const char*p=path;if(*p=='/')p++;while(*p){const char*q=p;while(*q&&*q!='/')q++;if(!*q){*dir=d;*leaf=p;return 1;}char part[13];int n=0;while(p<q&&n<12)part[n++]=*p++;part[n]=0;p=q+1;if(part[0]=='.'&&!part[1])continue;if(part[0]=='.'&&part[1]=='.'&&!part[2]){uint8_t pe[32];if(!d){continue;}if(scan(d,"..",pe,0,0)!=1)return 0;d=rd16(pe+26);continue;}uint8_t e[32];if(scan(d,part,e,0,0)!=1||!(e[11]&16))return 0;d=rd16(e+26);}*dir=d;*leaf=p;return 1;}
int fat_init(void){uint8_t s[512];ready=0;if(!ata_read_sector(0,s)||s[510]!=0x55||s[511]!=0xAA)return 0;part_lba=rd32(s+454);if(!part_lba||!ata_read_sector(part_lba,s))return 0;uint16_t bps=rd16(s+11),res=rd16(s+14);spc=s[13];fats=s[16];root_entries=rd16(s+17);sectors_per_fat=rd16(s+22);total_sectors=rd16(s+19);if(!total_sectors)total_sectors=rd32(s+32);if(bps!=512||!spc||!fats||!sectors_per_fat||!root_entries)return 0;root_sectors=((uint32_t)root_entries*32+511)/512;fat_lba=part_lba+res;root_lba=fat_lba+(uint32_t)fats*sectors_per_fat;data_lba=root_lba+root_sectors;data_sectors=total_sectors-(res+(uint32_t)fats*sectors_per_fat+root_sectors);cluster_count=data_sectors/spc;cwd_cluster=0;cwd_depth=0;ready=1;serial_write("AURORA_FAT16_READY\n");return 1;}
int fat_list_root(void){if(!ready&&!fat_init())return 0;int r=scan(cwd_cluster,0,0,0,0);if(r>=0)serial_write("AURORA_CMD_LS_OK\n");return r>=0;}
int fat_cat(const char*path){if(!ready&&!fat_init())return 0;uint16_t d;const char*n;uint8_t e[32],s[512];if(!resolve_dir(path,&d,&n)||!*n||scan(d,n,e,0,0)!=1||(e[11]&16))return 0;uint16_t c=rd16(e+26);uint32_t left=rd32(e+28);while(c>=2&&c<0xFFF8&&left){for(uint8_t q=0;q<spc&&left;q++){if(!ata_read_sector(clba(c)+q,s))return 0;uint32_t take=left>512?512:left;for(uint32_t i=0;i<take;i++)terminal_putc(s[i]);left-=take;}c=next_cluster(c);}terminal_write("\n");serial_write("AURORA_CMD_CAT_OK\n");return left==0;}
int fat_cd(const char*path){
 if(!path||!*path||(!ready&&!fat_init()))return 0;
 fat_cwd_t candidate;save_cwd(&candidate);
 const char*p=path;
 if(*p=='/'){candidate.cluster=0;candidate.depth=0;}
 while(*p){
  while(*p=='/')p++;
  if(!*p)break;
  char part[13];uint32_t n=0;
  while(*p&&*p!='/'){if(n>=sizeof(part)-1u)return 0;part[n++]=*p++;}
  part[n]=0;
  if(part[0]=='.'&&!part[1])continue;
  if(part[0]=='.'&&part[1]=='.'&&!part[2]){
   if(candidate.depth){candidate.depth--;candidate.cluster=candidate.depth?candidate.stack[candidate.depth-1u]:0;}
   continue;
  }
  uint8_t e[32];
  if(candidate.depth>=MAX_PATH_DEPTH||scan(candidate.cluster,part,e,0,0)!=1||!(e[11]&16))return 0;
  candidate.cluster=rd16(e+26);
  candidate.stack[candidate.depth]=candidate.cluster;
  cp(candidate.names[candidate.depth],part);candidate.depth++;
 }
 restore_cwd(&candidate);serial_write("AURORA_CMD_CD_OK\n");return 1;
}
void fat_pwd(void){terminal_write("/");for(uint8_t i=0;i<cwd_depth;i++){terminal_write(cwd_names[i]);if(i+1<cwd_depth)terminal_write("/");}terminal_write("\n");serial_write("AURORA_CMD_PWD_OK\n");}
static int create_at(uint16_t d,const char*n,uint8_t attr,uint16_t cl,uint32_t size){uint8_t s[512];uint32_t l;int o;if(!*n||scan(d,n,0,0,0)==1||!free_slot(d,&l,&o)||!ata_read_sector(l,s))return 0;entry(s+o,n,attr,cl,size);return ata_write_sector(l,s);}
int fat_touch(const char*path){uint16_t d;const char*n;if(!ready&&!fat_init())return 0;if(!resolve_dir(path,&d,&n)||!create_at(d,n,0x20,0,0))return 0;serial_write("AURORA_CMD_TOUCH_OK\n");return 1;}
int fat_mkdir(const char*path){uint16_t d;const char*n;uint8_t s[512];if(!ready&&!fat_init())return 0;if(!resolve_dir(path,&d,&n)||!*n||scan(d,n,0,0,0)==1)return 0;uint16_t cl=alloc_cluster();if(!cl||!create_at(d,n,0x10,cl,0)){if(cl)free_chain(cl);return 0;}for(int i=0;i<512;i++)s[i]=0;entry(s,".",0x10,cl,0);entry(s+32,"..",0x10,d,0);if(!ata_write_sector(clba(cl),s))return 0;serial_write("AURORA_CMD_MKDIR_OK\n");return 1;}
/* Open readers pin directory entries until close, preventing chain replacement. */
static fat_file_ref_t read_locks[FAT_OPEN_MAX];
static int fat_entry_locked(uint32_t lba,uint16_t offset){
 for(uint32_t i=0;i<FAT_OPEN_MAX;i++)if(read_locks[i].active&&read_locks[i].lba==lba&&read_locks[i].offset==offset)return 1;
 return 0;
}
int fat_file_open(const char*path,fat_file_ref_t*ref){
 uint16_t dir;const char*name;uint8_t e[32];uint32_t lba;int offset;
 if(!ref||!path||(!ready&&!fat_init())||!resolve_dir(path,&dir,&name)||!*name||scan(dir,name,e,&lba,&offset)!=1||(e[11]&16))return 0;
 uint32_t size=rd32(e+28),bytes=(uint32_t)spc*512u;
 if(!bytes||(size&&(size-1u)/bytes+1u>cluster_count))return 0;
 for(uint32_t i=0;i<FAT_OPEN_MAX;i++)if(!read_locks[i].active){
  fat_file_ref_t r={size,lba,rd16(e+26),(uint16_t)offset,(uint8_t)(i+1u)};
  read_locks[i]=r;*ref=r;return 1;
 }
 return 0;
}
void fat_file_close(fat_file_ref_t*ref){
 if(!ref||!ref->active||ref->active>FAT_OPEN_MAX)return;
 read_locks[ref->active-1u].active=0;ref->active=0;
}
int fat_file_read(const fat_file_ref_t*ref,uint32_t offset,uint8_t*buffer,uint32_t capacity,uint32_t*count){
 if(!ref||!ref->active||ref->active>FAT_OPEN_MAX||!read_locks[ref->active-1u].active||!count||(!buffer&&capacity))return 0;
 *count=0;if(offset>=ref->size||!capacity)return 1;
 uint32_t bytes=(uint32_t)spc*512u,skip=offset/bytes,within=offset%bytes;
 uint32_t left=ref->size-offset;if(left>capacity)left=capacity;
 uint16_t cluster=ref->cluster;uint8_t sector[512];uint32_t done=0;
 for(uint32_t traversed=0;traversed<cluster_count;traversed++){
  if(cluster<2u||cluster>=0xFFF0u||cluster>=cluster_count+2u)return 0;
  if(skip)skip--;
  else{
   for(uint32_t q=within/512u;q<spc&&left;q++){
    if(!ata_read_sector(clba(cluster)+q,sector))return 0;
    uint32_t start=within%512u,take=512u-start;if(take>left)take=left;
    for(uint32_t j=0;j<take;j++)buffer[done+j]=sector[start+j];
    done+=take;left-=take;within=0;
   }
   if(!left){*count=done;return 1;}
  }
  cluster=next_cluster(cluster);
 }
 return 0;
}
int fat_write_bytes(const char*path,const uint8_t*text,uint32_t len){uint16_t d;const char*n;uint8_t e[32],s[512];uint32_t elba=0;int eo=0;if(!ready&&!fat_init()||!resolve_dir(path,&d,&n)||!*n)return 0;int found=scan(d,n,e,&elba,&eo);if(found==1&&((e[11]&16)||fat_entry_locked(elba,(uint16_t)eo)))return 0;uint32_t bytes_per_cluster=(uint32_t)spc*512,need=(len+bytes_per_cluster-1)/bytes_per_cluster;uint16_t first=0,last=0;for(uint32_t k=0;k<need;k++){uint16_t c=alloc_cluster();if(!c){if(first)free_chain(first);return 0;}if(!first)first=c;if(last&&!fat_set(last,c)){free_chain(first);return 0;}last=c;}uint32_t pos=0;uint16_t c=first;while(c>=2&&c<0xFFF8&&pos<len){for(uint8_t q=0;q<spc;q++){for(int i=0;i<512;i++)s[i]=0;for(int i=0;i<512&&pos<len;i++)s[i]=text[pos++];if(!ata_write_sector(clba(c)+q,s)){free_chain(first);return 0;}}c=next_cluster(c);}if(found!=1){if(!create_at(d,n,0x20,first,len)){if(first)free_chain(first);return 0;}if(scan(d,n,e,&elba,&eo)!=1)return 0;}else{uint16_t old=rd16(e+26);if(!ata_read_sector(elba,s))return 0;s[eo+26]=first;s[eo+27]=first>>8;s[eo+28]=len;s[eo+29]=len>>8;s[eo+30]=len>>16;s[eo+31]=len>>24;if(!ata_write_sector(elba,s))return 0;if(old)free_chain(old);}serial_write("AURORA_CMD_WRITE_OK\n");return 1;}
int fat_write_file(const char*path,const char*text){uint32_t len=0;if(!text)return 0;while(text[len])len++;return fat_write_bytes(path,(const uint8_t*)text,len);}
int fat_rm(const char*path){uint16_t d;const char*n;uint8_t e[32],s[512];uint32_t l;int o;if(!ready&&!fat_init()||!resolve_dir(path,&d,&n)||scan(d,n,e,&l,&o)!=1||(e[11]&16)||fat_entry_locked(l,(uint16_t)o))return 0;uint16_t c=rd16(e+26);if(!ata_read_sector(l,s))return 0;s[o]=0xE5;if(!ata_write_sector(l,s))return 0;if(c)free_chain(c);serial_write("AURORA_CMD_RM_OK\n");return 1;}
static int dir_empty(uint16_t d){uint8_t s[512];uint16_t c=d;while(c>=2&&c<0xFFF8){for(uint8_t q=0;q<spc;q++){if(!ata_read_sector(clba(c)+q,s))return 0;for(int o=0;o<512;o+=32){if(s[o]==0)return 1;if(s[o]==0xE5||s[o+11]==0x0F||(s[o+11]&8))continue;if(s[o]=='.'&&(s[o+1]==' '||s[o+1]=='.'))continue;return 0;}}c=next_cluster(c);}return 1;}
int fat_rmdir(const char*path){uint16_t d;const char*n;uint8_t e[32],s[512];uint32_t l;int o;if(!ready&&!fat_init()||!resolve_dir(path,&d,&n)||scan(d,n,e,&l,&o)!=1||!(e[11]&16))return 0;uint16_t c=rd16(e+26);if(!c||!dir_empty(c)||!ata_read_sector(l,s))return 0;s[o]=0xE5;if(!ata_write_sector(l,s))return 0;free_chain(c);serial_write("AURORA_CMD_RMDIR_OK\n");return 1;}
int fat_read_file(const char*path,uint8_t*buffer,uint32_t capacity,uint32_t*size){
 uint16_t d;const char*n;uint8_t e[32],s[512];
 if(size)*size=0;if(!buffer||!capacity||(!ready&&!fat_init())||!resolve_dir(path,&d,&n)||!*n||scan(d,n,e,0,0)!=1||(e[11]&16))return 0;
 uint32_t total=rd32(e+28);if(total>capacity)return 0;uint16_t c=rd16(e+26);uint32_t pos=0;
 while(c>=2&&c<0xFFF8&&pos<total){for(uint8_t q=0;q<spc&&pos<total;q++){if(!ata_read_sector(clba(c)+q,s))return 0;uint32_t take=total-pos>512?512:total-pos;for(uint32_t i=0;i<take;i++)buffer[pos++]=s[i];}c=next_cluster(c);}
 if(pos!=total)return 0;if(size)*size=total;serial_write("AURORA_FAT_BINARY_READ_OK\n");return 1;
}
int fat_read_root_file(const char*n){return fat_cat(n);}

static int append_dir_name(char*buffer,uint32_t capacity,uint32_t*pos,const uint8_t*e){
 uint32_t p=*pos;
 for(int i=0;i<8&&e[i]!=' ';i++){if(p+1>=capacity)return 0;buffer[p++]=(char)e[i];}
 if(e[8]!=' '){if(p+1>=capacity)return 0;buffer[p++]='.';for(int i=8;i<11&&e[i]!=' ';i++){if(p+1>=capacity)return 0;buffer[p++]=(char)e[i];}}
 if(e[11]&16){if(p+1>=capacity)return 0;buffer[p++]='/';}
 if(p+1>=capacity)return 0;buffer[p++]='\n';*pos=p;return 1;
}
int fat_list_dir_text(const char*path,char*buffer,uint32_t capacity,uint32_t*size){
 if(size)*size=0;if(!buffer||capacity<2||(!ready&&!fat_init()))return 0;
 uint16_t dir=0;
 if(path&&*path&&!(path[0]=='/'&&!path[1])){
  uint16_t parent;const char*leaf;uint8_t e[32];
  if(!resolve_dir(path,&parent,&leaf))return 0;
  if(!*leaf)dir=parent;else if(scan(parent,leaf,e,0,0)!=1||!(e[11]&16))return 0;else dir=rd16(e+26);
 }
 uint8_t s[512];uint32_t pos=0,sectors=dir?spc:root_sectors;uint16_t cl=dir;
 for(;;){
  uint32_t base=dir?clba(cl):root_lba;
  for(uint32_t q=0;q<sectors;q++){if(!ata_read_sector(base+q,s))return 0;for(int o=0;o<512;o+=32){uint8_t*e=s+o;if(e[0]==0){buffer[pos]=0;if(size)*size=pos;return 1;}if(e[0]==0xE5||e[11]==0x0F||(e[11]&8))continue;if(!append_dir_name(buffer,capacity,&pos,e))return 0;}}
  if(!dir)break;cl=next_cluster(cl);if(cl<2||cl>=0xFFF8)break;
 }
 buffer[pos]=0;if(size)*size=pos;return 1;
}

int fat_getcwd_text(char*buffer,uint32_t capacity){
 if(!buffer||capacity<2||(!ready&&!fat_init()))return 0;
 uint32_t p=0;buffer[p++]='/';
 for(uint8_t d=0;d<cwd_depth;d++){
  for(uint32_t i=0;cwd_names[d][i];i++){if(p+1>=capacity)return 0;buffer[p++]=cwd_names[d][i];}
  if(d+1<cwd_depth){if(p+1>=capacity)return 0;buffer[p++]='/';}
 }
 buffer[p]=0;return 1;
}

#define FAT_PROCESS_CONTEXTS 8u
static struct{uint32_t pid;fat_cwd_t cwd;} process_cwds[FAT_PROCESS_CONTEXTS];
static void save_cwd(fat_cwd_t*out){
 out->cluster=cwd_cluster;out->depth=cwd_depth;
 for(uint32_t i=0;i<FAT_PATH_DEPTH;i++){out->stack[i]=cwd_stack[i];for(uint32_t j=0;j<13;j++)out->names[i][j]=cwd_names[i][j];}
}
static void restore_cwd(const fat_cwd_t*in){
 cwd_cluster=in->cluster;cwd_depth=in->depth;
 for(uint32_t i=0;i<FAT_PATH_DEPTH;i++){cwd_stack[i]=in->stack[i];for(uint32_t j=0;j<13;j++)cwd_names[i][j]=in->names[i][j];}
}
static int cwd_slot(uint32_t pid,int create){
 int free=-1;
 for(uint32_t i=0;i<FAT_PROCESS_CONTEXTS;i++){
  if(process_cwds[i].pid==pid)return (int)i;
  if(!process_cwds[i].pid&&free<0)free=(int)i;
 }
 if(!create||free<0)return -1;
 process_cwds[free].pid=pid;
 uint8_t*p=(uint8_t*)&process_cwds[free].cwd;for(uint32_t i=0;i<sizeof(fat_cwd_t);i++)p[i]=0;
 return free;
}
int fat_process_enter(uint32_t pid,fat_cwd_t*saved){
 if(!pid||!saved||(!ready&&!fat_init()))return 0;
 int slot=cwd_slot(pid,1);if(slot<0)return 0;
 save_cwd(saved);restore_cwd(&process_cwds[slot].cwd);return 1;
}
void fat_process_leave(uint32_t pid,const fat_cwd_t*saved){
 int slot=cwd_slot(pid,0);if(slot>=0)save_cwd(&process_cwds[slot].cwd);
 restore_cwd(saved);
}
int fat_process_inherit(uint32_t pid){
 if(!pid)return 0;int slot=cwd_slot(pid,1);if(slot<0)return 0;
 save_cwd(&process_cwds[slot].cwd);serial_write("AURORA_PROCESS_CWD_INHERIT_OK\n");return 1;
}
void fat_process_release(uint32_t pid){
 int slot=cwd_slot(pid,0);if(slot>=0)process_cwds[slot].pid=0;
}

int fat_stat(const char*path,aurora_file_info_t*out){
 if(!path||!*path||!out||(!ready&&!fat_init()))return 0;
 if((path[0]=='/'&&!path[1])||(path[0]=='.'&&!path[1])||(path[0]=='.'&&path[1]=='.'&&!path[2])){
  out->size=0;out->type=2;return 1;
 }
 uint16_t parent;const char*leaf;uint8_t e[32];
 if(!resolve_dir(path,&parent,&leaf))return 0;
 if(!*leaf){out->size=0;out->type=2;return 1;}
 if(scan(parent,leaf,e,0,0)!=1)return 0;
 out->size=rd32(e+28);out->type=(e[11]&16)?2u:1u;return 1;
}
int fat_rename(const char*source,const char*destination){
 uint16_t sd,dd;const char*sn,*dn;uint8_t e[32],sector[512];uint32_t lba;int off;
 if(!source||!*source||!destination||!*destination||(!ready&&!fat_init()))return 0;
 if(!resolve_dir(source,&sd,&sn)||!*sn||!resolve_dir(destination,&dd,&dn)||!*dn||sd!=dd)return 0;
 if(scan(sd,sn,e,&lba,&off)!=1||scan(dd,dn,0,0,0)!=0||fat_entry_locked(lba,(uint16_t)off))return 0;
 if((sn[0]=='.'&&!sn[1])||(sn[0]=='.'&&sn[1]=='.'&&!sn[2])||(dn[0]=='.'&&!dn[1])||(dn[0]=='.'&&dn[1]=='.'&&!dn[2]))return 0;
 char name[11];to83(dn,name);
 if(!ata_read_sector(lba,sector))return 0;
 for(int i=0;i<11;i++)sector[off+i]=(uint8_t)name[i];
 if(!ata_write_sector(lba,sector))return 0;
 serial_write("AURORA_FAT_RENAME_OK\n");return 1;
}
int fat_copy_file(const char*source,const char*destination){
 if(!source||!*source||!destination||!*destination||(!ready&&!fat_init()))return 0;
 uint16_t sd,dd;const char*sn,*dn;uint8_t se[32],de[32],sector[512];uint32_t sl,dl;int so,doff;
 if(!resolve_dir(source,&sd,&sn)||!*sn||scan(sd,sn,se,&sl,&so)!=1||(se[11]&16))return 0;
 if(!resolve_dir(destination,&dd,&dn)||!*dn)return 0;
 int exists=scan(dd,dn,de,&dl,&doff);
 if(exists<0||(exists==1&&((de[11]&16)||(sl==dl&&so==doff)||fat_entry_locked(dl,(uint16_t)doff))))return 0;
 uint32_t size=rd32(se+28),left=size,cluster_bytes=(uint32_t)spc*512u;
 if(size&&(size-1u)/cluster_bytes+1u>cluster_count)return 0;
 uint16_t source_cluster=rd16(se+26),first=0,last=0;
 const char*failure="AURORA_FAT_COPY_CHAIN_INVALID\n";
 while(left){
  failure="AURORA_FAT_COPY_CHAIN_INVALID\n";
  if(source_cluster<2u||source_cluster>=0xFFF0u||source_cluster>=cluster_count+2u)goto fail;
  failure="AURORA_FAT_COPY_ALLOC_FAILED\n";
  uint16_t cluster=alloc_cluster();if(!cluster)goto fail;
  if(!first)first=cluster;
  failure="AURORA_FAT_COPY_LINK_FAILED\n";
  if(last&&!fat_set(last,cluster)){fat_set(cluster,0);goto fail;}
  last=cluster;
  for(uint32_t q=0;q<spc&&left;q++){
   failure="AURORA_FAT_COPY_READ_FAILED\n";
   if(!ata_read_sector(clba(source_cluster)+q,sector))goto fail;
   uint32_t take=left>512u?512u:left;
   for(uint32_t i=take;i<512u;i++)sector[i]=0;
   failure="AURORA_FAT_COPY_WRITE_FAILED\n";
   if(!ata_write_sector(clba(cluster)+q,sector))goto fail;
   left-=take;
  }
  if(left)source_cluster=next_cluster(source_cluster);
 }
 /* Publish the new chain only after every sector has been copied. */
 failure="AURORA_FAT_COPY_PUBLISH_FAILED\n";
 if(exists==1){
  if(!ata_read_sector(dl,sector))goto fail;
  sector[doff+26]=(uint8_t)first;sector[doff+27]=(uint8_t)(first>>8);
  for(uint32_t i=0;i<4;i++)sector[doff+28+i]=(uint8_t)(size>>(8u*i));
  if(!ata_write_sector(dl,sector))goto fail;
  uint16_t old=rd16(de+26);if(old)free_chain(old);
 }else if(!create_at(dd,dn,0x20,first,size))goto fail;
 serial_write("AURORA_FAT_COPY_OK\n");return 1;
fail:
 serial_write(failure);
 if(first)free_chain(first);
 serial_write("AURORA_FAT_COPY_CLEANUP_OK\n");return 0;
}

