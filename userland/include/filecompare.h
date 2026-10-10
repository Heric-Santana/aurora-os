#ifndef AURORA_FILECOMPARE_H
#define AURORA_FILECOMPARE_H
#include <stdint.h>
typedef int32_t (*aurora_compare_reader_t)(void*,uint8_t*,uint32_t);
/* 0 = equal, 1 = different, -1 = read error; offset is zero based. */
static inline int filecompare_stream(aurora_compare_reader_t read,void*a,void*b,uint32_t*offset){
 uint8_t left[256],right[256];uint32_t lp=0,rp=0,ln=0,rn=0;int leof=0,reof=0;
 *offset=0;
 for(;;){
  if(lp==ln&&!leof){int32_t n=read(a,left,sizeof(left));if(n<0||n>(int32_t)sizeof(left))return -1;ln=(uint32_t)n;lp=0;leof=!n;}
  if(rp==rn&&!reof){int32_t n=read(b,right,sizeof(right));if(n<0||n>(int32_t)sizeof(right))return -1;rn=(uint32_t)n;rp=0;reof=!n;}
  if(leof||reof)return leof&&reof?0:1;
  uint32_t count=ln-lp;if(count>rn-rp)count=rn-rp;
  for(uint32_t i=0;i<count;i++){if(left[lp++]!=right[rp++])return 1;(*offset)++;}
 }
}
#endif
