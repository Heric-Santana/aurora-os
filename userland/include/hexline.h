#ifndef AURORA_HEXLINE_H
#define AURORA_HEXLINE_H
#include <stdint.h>
/* One display row needs 78 bytes including the terminator. */
static inline uint32_t aurora_hexline(char*out,uint32_t capacity,uint32_t offset,const uint8_t*data,uint32_t count){
 if(!out||capacity<78u||!data||!count||count>16u)return 0;
 static const char digits[]="0123456789ABCDEF";uint32_t n=0;
 for(uint32_t i=0;i<8;i++)out[n++]=digits[(offset>>(28u-4u*i))&15u];
 out[n++]=' ';out[n++]=' ';
 for(uint32_t i=0;i<16;i++){
  out[n++]=i<count?digits[data[i]>>4]:' ';
  out[n++]=i<count?digits[data[i]&15u]:' ';out[n++]=' ';
 }
 out[n++]='|';
 for(uint32_t i=0;i<16;i++)out[n++]=i<count?(data[i]>=32u&&data[i]<=126u?(char)data[i]:'.'):' ';
 out[n++]='|';out[n++]='\n';out[n]=0;return n;
}
#endif
