#include "../kernel/elf.c"
static uint8_t fixture[512];
static void reset(void){
 for(uint32_t i=0;i<sizeof(fixture);i++)fixture[i]=0;
 ehdr_t*h=(ehdr_t*)fixture;
 h->ident[0]=0x7F;h->ident[1]='E';h->ident[2]='L';h->ident[3]='F';
 h->ident[4]=h->ident[5]=h->ident[6]=1;
 h->type=2;h->machine=3;h->version=1;h->entry=USER_MIN;
 h->ehsize=sizeof(ehdr_t);h->phoff=sizeof(ehdr_t);h->phentsize=sizeof(phdr_t);h->phnum=1;
 phdr_t*p=(phdr_t*)(fixture+h->phoff);
 p->type=1;p->off=256;p->vaddr=USER_MIN;p->filesz=1;p->memsz=4096;p->flags=5;
}
int main(void){
 ehdr_t*h=(ehdr_t*)fixture;phdr_t*p=(phdr_t*)(fixture+sizeof(ehdr_t));
 reset();if(!validate_image(fixture,sizeof(fixture)))return 1;
 if(validate_image(fixture,sizeof(ehdr_t)-1))return 2;
 reset();h->phoff=0xFFFFFFF0u;if(validate_image(fixture,sizeof(fixture)))return 3;
 reset();h->phnum=65535;if(validate_image(fixture,sizeof(fixture)))return 4;
 reset();h->entry=USER_MIN+8192;if(validate_image(fixture,sizeof(fixture)))return 5;
 reset();p->flags=6;if(validate_image(fixture,sizeof(fixture)))return 6;
 reset();p->filesz=4097;if(validate_image(fixture,sizeof(fixture)))return 7;
 reset();p->vaddr=USER_MAX-4096;p->memsz=8192;if(validate_image(fixture,sizeof(fixture)))return 8;
 reset();p->align=3;if(validate_image(fixture,sizeof(fixture)))return 9;
 reset();p->align=4096;if(validate_image(fixture,sizeof(fixture)))return 10;
 reset();h->phnum=2;phdr_t*q=p+1;*q=*p;if(validate_image(fixture,sizeof(fixture)))return 11;
 reset();h->phnum=0;if(validate_image(fixture,sizeof(fixture)))return 12;
 reset();p->off=0xFFFFFFFFu;if(validate_image(fixture,sizeof(fixture)))return 13;
 reset();h->version=2;if(validate_image(fixture,sizeof(fixture)))return 14;
 return 0;
}
