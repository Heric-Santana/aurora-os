#ifndef AURORA_TAILLINES_H
#define AURORA_TAILLINES_H
#include <stdint.h>
typedef struct{uint32_t newlines;uint8_t last,nonempty;} aurora_taillines_t;
static inline void taillines_feed(aurora_taillines_t*s,const uint8_t*data,uint32_t size){
 for(uint32_t i=0;i<size;i++){if(data[i]=='\n')s->newlines++;s->last=data[i];s->nonempty=1;}
}
static inline uint32_t taillines_skip(const aurora_taillines_t*s,uint32_t wanted){
 uint32_t total=s->newlines+(s->nonempty&&s->last!='\n');
 return total>wanted?total-wanted:0;
}
static inline uint32_t taillines_start(uint32_t*skip,const uint8_t*data,uint32_t size){
 uint32_t pos=0;while(pos<size&&*skip){if(data[pos++]=='\n')(*skip)--;}return pos;
}
#endif
