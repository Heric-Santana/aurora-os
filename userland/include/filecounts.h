#ifndef AURORA_FILECOUNTS_H
#define AURORA_FILECOUNTS_H
#include <stdint.h>
typedef struct{uint32_t lines,words,bytes;uint8_t in_word;} aurora_filecounts_t;
/* ASCII whitespace, LF line counting, and raw bytes; state spans read chunks. */
static inline void filecounts_feed(aurora_filecounts_t*c,const uint8_t*data,uint32_t size){
 for(uint32_t i=0;i<size;i++){
  uint8_t ch=data[i];int space=ch==' '||(ch>='\t'&&ch<='\r');
  c->bytes++;if(ch=='\n')c->lines++;
  if(!space&&!c->in_word)c->words++;
  c->in_word=!space;
 }
}
static inline uint32_t filecounts_format(char*out,uint32_t capacity,const aurora_filecounts_t*c){
 if(!out||!c||capacity<34u)return 0;
 uint32_t values[3]={c->lines,c->words,c->bytes},used=0;
 for(uint32_t i=0;i<3;i++){
  char digits[10];uint32_t n=0,value=values[i];
  do{digits[n++]=(char)('0'+value%10u);value/=10u;}while(value);
  while(n)out[used++]=digits[--n];
  out[used++]=i==2?'\n':' ';
 }
 out[used]=0;return used;
}
#endif
