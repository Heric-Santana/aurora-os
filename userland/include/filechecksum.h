#ifndef AURORA_FILECHECKSUM_H
#define AURORA_FILECHECKSUM_H
#include <stdint.h>
/* CRC-32/ISO-HDLC: reflected polynomial, initial and final XOR 0xFFFFFFFF. */
static inline uint32_t crc32_feed(uint32_t state,const uint8_t*data,uint32_t size){
 for(uint32_t i=0;i<size;i++){
  state^=data[i];
  for(uint32_t bit=0;bit<8;bit++)state=(state>>1)^((state&1u)?0xEDB88320u:0u);
 }
 return state;
}
typedef int32_t (*aurora_checksum_reader_t)(void*,uint8_t*,uint32_t);
static inline int filechecksum_stream(aurora_checksum_reader_t read,void*ctx,uint32_t*out){
 uint8_t data[256];uint32_t state=0xFFFFFFFFu;
 for(;;){int32_t n=read(ctx,data,sizeof(data));if(n<0||n>(int32_t)sizeof(data))return -1;if(!n)break;state=crc32_feed(state,data,(uint32_t)n);}
 *out=state^0xFFFFFFFFu;return 0;
}
static inline uint32_t filechecksum_format(char*out,uint32_t capacity,uint32_t crc){
 if(!out||capacity<10u)return 0;
 const char*hex="0123456789ABCDEF";
 for(uint32_t i=0;i<8;i++)out[i]=hex[(crc>>(28u-4u*i))&15u];
 out[8]='\n';out[9]=0;return 9;
}
#endif
