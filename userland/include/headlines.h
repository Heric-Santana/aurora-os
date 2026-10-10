#ifndef AURORA_HEADLINES_H
#define AURORA_HEADLINES_H
#include <stdint.h>
/* Return the prefix ending at the requested LF, across arbitrary read chunks. */
static inline uint32_t headlines_take(uint32_t*remaining,const uint8_t*data,uint32_t size){
 uint32_t used=0;
 while(used<size&&*remaining){if(data[used++]=='\n')(*remaining)--;}
 return used;
}
#endif
