#ifndef AURORA_WAITARGS_H
#define AURORA_WAITARGS_H
#include <stdint.h>
/* Strict decimal PID and optional timeout in milliseconds; no mutation. */
static inline int aurora_wait_arguments(const char*p,uint32_t*pid,uint32_t*timeout){
 uint32_t values[2]={0,0},count=0;
 while(*p==' ')p++;
 while(*p){
  if(count==2||*p<'0'||*p>'9')return 0;
  uint32_t value=0;
  do{uint32_t digit=(uint32_t)(*p++-'0');if(value>(0xFFFFFFFFu-digit)/10u)return 0;value=value*10u+digit;}while(*p>='0'&&*p<='9');
  if(*p&&*p!=' ')return 0;
  values[count++]=value;while(*p==' ')p++;
 }
 if(!count||!values[0]||values[1]>60000u)return 0;
 *pid=values[0];*timeout=values[1];return 1;
}
#endif
