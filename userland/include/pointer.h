#ifndef AURORA_POINTER_H
#define AURORA_POINTER_H
#include <stdint.h>
typedef struct{int32_t x,y;} aurora_pointer_t;
static inline int32_t pointer_axis(int32_t position,int32_t delta,int32_t maximum){
 if(delta>0&&delta>maximum-position)return maximum;
 if(delta<0&&delta < -position)return 0;
 return position+delta;
}
/* VGA 80x25 text cells use a 9x16 display grid. */
static inline void pointer_move(aurora_pointer_t*p,int32_t dx,int32_t dy){p->x=pointer_axis(p->x,dx,719);p->y=pointer_axis(p->y,dy,399);}
#endif
