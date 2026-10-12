#include <aurora/mousedecode.h>
static int packet(mouse_decoder_t*d,uint8_t a,uint8_t b,uint8_t c,mouse_event_t*out){return !mouse_decode(d,a,out)&&!mouse_decode(d,b,out)&&mouse_decode(d,c,out);}
int main(void){
 mouse_decoder_t d={0};mouse_event_t e={99,99,99};
 if(mouse_decode(&d,0,&e)||d.used||e.dx!=99)return 1;
 if(!packet(&d,8,15,7,&e)||e.dx!=15||e.dy!=-7||e.buttons)return 2;
 if(!packet(&d,0x39,0xF1,0xF9,&e)||e.dx!=-15||e.dy!=7||e.buttons!=1)return 3;
 if(!packet(&d,0x0E,0,0,&e)||e.dx||e.dy||e.buttons!=6)return 4;
 if(!packet(&d,0x38,0,0,&e)||e.dx!=-256||e.dy!=256)return 5;
 if(mouse_decode(&d,0xC8,&e)||mouse_decode(&d,255,&e)||mouse_decode(&d,255,&e)||d.used)return 6;
 if(!packet(&d,8,255,255,&e)||e.dx!=255||e.dy!=-255)return 7;
 if(mouse_decode(&d,8,0)||mouse_decode(&d,0,0)||mouse_decode(&d,0,0)||d.used)return 8;
 return 0;
}
