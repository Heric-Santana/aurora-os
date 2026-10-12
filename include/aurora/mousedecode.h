#ifndef AURORA_MOUSEDECODE_H
#define AURORA_MOUSEDECODE_H
#include <stdint.h>
typedef struct{int32_t dx,dy;uint32_t buttons;} mouse_event_t;
typedef struct{uint8_t bytes[3],used;} mouse_decoder_t;
/* Standard three-byte PS/2 packets; screen Y increases downward. */
static inline int mouse_decode(mouse_decoder_t*d,uint8_t byte,mouse_event_t*out){
 if(!d->used&&!(byte&8u))return 0;
 d->bytes[d->used++]=byte;if(d->used!=3)return 0;d->used=0;
 uint8_t flags=d->bytes[0];if((flags&0xC0u)||!out)return 0;
 out->dx=(int32_t)d->bytes[1]-((flags&0x10u)?256:0);
 out->dy=-((int32_t)d->bytes[2]-((flags&0x20u)?256:0));
 out->buttons=flags&7u;return 1;
}
#endif
