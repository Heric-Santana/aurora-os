#include <aurora/keydecode.h>
int main(void){
 keyboard_decoder_t d={0};
 if(keyboard_decode(&d,0x10)!='q'||keyboard_decode(&d,0x90))return 1;
 if(keyboard_decode(&d,0xE0)||keyboard_decode(&d,0x48)!=AURORA_KEY_UP)return 2;
 if(keyboard_decode(&d,0xE0)||keyboard_decode(&d,0xC8)||d.extended)return 3;
 if(keyboard_decode(&d,0xE0)||keyboard_decode(&d,0x50)!=AURORA_KEY_DOWN)return 4;
 if(keyboard_decode(&d,0xE0)||keyboard_decode(&d,0x10)||keyboard_decode(&d,0x10)!='q')return 5;
 uint8_t pause[]={0xE1,0x1D,0x45,0xE1,0x9D,0xC5};
 for(uint32_t i=0;i<6;i++)if(keyboard_decode(&d,pause[i]))return 6;
 if(keyboard_decode(&d,0x1C)!='\n'||keyboard_decode(&d,0xE0)||keyboard_decode(&d,0x1C)!='\n')return 7;
 return 0;
}
