#include <aurora/bootdisk.h>
#define IDENTITY_LIMIT (128u*1024u*1024u)
static uint8_t*disk;
static uint32_t sectors;
static uint32_t read32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int bootdisk_attach(void*image,uint32_t size){
 disk=0;sectors=0;
 if(!image||size<1024u||(size&511u)||size>32u*1024u*1024u)return 0;
 uint8_t*p=image;uint32_t start=read32(p+454),count=read32(p+458),total=size/512u;
 if(p[510]!=0x55||p[511]!=0xAA||p[450]!=6||!start||!count||start>=total||count>total-start)return 0;
 uint8_t*volume=p+start*512u;
 if(volume[510]!=0x55||volume[511]!=0xAA||volume[11]!=0||volume[12]!=2)return 0;
 disk=p;sectors=total;return 1;
}
int bootdisk_init(uint32_t info){
 disk=0;sectors=0;
 if(!info||info>IDENTITY_LIMIT-28u)return 0;
 const uint32_t*m=(const uint32_t*)info;
 if(!(m[0]&(1u<<3))||!m[5]||m[5]>32u||!m[6]||m[6]>IDENTITY_LIMIT-m[5]*16u)return 0;
 const uint32_t*module=(const uint32_t*)m[6];
 for(uint32_t i=0;i<m[5];i++,module+=4){
  uint32_t start=module[0],end=module[1];
  if(start>=0x100000u&&end>start&&end<=IDENTITY_LIMIT&&bootdisk_attach((void*)start,end-start))return 1;
 }
 return 0;
}
int bootdisk_present(void){return disk!=0;}
int bootdisk_read(uint32_t sector,void*buffer){
 if(!disk||!buffer||sector>=sectors)return 0;
 uint8_t*out=buffer;for(uint32_t i=0;i<512u;i++)out[i]=disk[sector*512u+i];return 1;
}
int bootdisk_write(uint32_t sector,const void*buffer){
 if(!disk||!buffer||sector>=sectors)return 0;
 const uint8_t*in=buffer;for(uint32_t i=0;i<512u;i++)disk[sector*512u+i]=in[i];return 1;
}
