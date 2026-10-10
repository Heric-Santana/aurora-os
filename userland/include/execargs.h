#ifndef AURORA_EXECARGS_H
#define AURORA_EXECARGS_H
#include <stdint.h>
typedef struct{char*program;char*args;uint32_t timeout_ms;} aurora_exec_args_t;
/* Optional -t deadline precedes the program. Split only after validation. */
static inline int aurora_exec_arguments(char*p,int allow_timeout,aurora_exec_args_t*out){
 uint32_t timeout=0;while(*p==' ')p++;
 if(p[0]=='-'&&p[1]=='t'&&(p[2]==' '||p[2]==0)){
  if(!allow_timeout)return 0;
  p+=2;while(*p==' ')p++;if(*p<'0'||*p>'9')return 0;
  do{uint32_t digit=(uint32_t)(*p++-'0');if(timeout>(60000u-digit)/10u)return 0;timeout=timeout*10u+digit;}while(*p>='0'&&*p<='9');
  if(!timeout||*p!=' ')return 0;
  while(*p==' ')p++;
 }
 if(!*p)return 0;
 char*args=p;while(*args&&*args!=' ')args++;
 if(*args){*args++=0;while(*args==' ')args++;if(!*args)args=0;}else args=0;
 out->program=p;out->args=args;out->timeout_ms=timeout;return 1;
}
#endif
