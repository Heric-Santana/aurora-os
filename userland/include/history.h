#ifndef AURORA_HISTORY_H
#define AURORA_HISTORY_H
#include <stdint.h>
#define AURORA_HISTORY_COUNT 8u
#define AURORA_HISTORY_LENGTH 128u
typedef struct{char entries[8][128],draft[128];uint32_t count,next,browse;} aurora_history_t;
static inline void history_copy(char*out,const char*in){uint32_t i=0;while(i<127u&&in[i]){out[i]=in[i];i++;}out[i]=0;}
static inline int history_equal(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static inline const char*history_at(const aurora_history_t*h,uint32_t index){return index<h->count?h->entries[(h->next+8u-h->count+index)%8u]:0;}
static inline void history_push(aurora_history_t*h,const char*line){
 h->browse=0;if(!*line)return;
 if(h->count&&history_equal(history_at(h,h->count-1u),line))return;
 history_copy(h->entries[h->next],line);h->next=(h->next+1u)%8u;if(h->count<8u)h->count++;
}
static inline const char*history_move(aurora_history_t*h,int older,const char*current){
 if(!h->count)return 0;
 if(older){if(!h->browse)history_copy(h->draft,current);if(h->browse<h->count)h->browse++;}
 else{if(!h->browse)return 0;h->browse--;}
 return h->browse?history_at(h,h->count-h->browse):h->draft;
}
#endif
