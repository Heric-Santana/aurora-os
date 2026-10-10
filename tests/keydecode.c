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
 if(keyboard_decode(&d,0x2A)||keyboard_decode(&d,0x1E)!='A'||keyboard_decode(&d,0x02)!='!')return 8;
 if(keyboard_decode(&d,0x36)||keyboard_decode(&d,0xAA)||keyboard_decode(&d,0x10)!='Q')return 9;
 if(keyboard_decode(&d,0xB6)||keyboard_decode(&d,0x10)!='q')return 10;
 if(keyboard_decode(&d,0x3A)||keyboard_decode(&d,0x3A)||keyboard_decode(&d,0x1E)!='A'||keyboard_decode(&d,0x02)!='1')return 11;
 if(keyboard_decode(&d,0x2A)||keyboard_decode(&d,0x1E)!='a'||keyboard_decode(&d,0x35)!='?')return 12;
 if(keyboard_decode(&d,0xAA)||keyboard_decode(&d,0xBA)||keyboard_decode(&d,0x3A)||keyboard_decode(&d,0xBA)||keyboard_decode(&d,0x1E)!='a')return 13;
 if(keyboard_decode(&d,0xE0)||keyboard_decode(&d,0x2A)||keyboard_decode(&d,0x1E)!='a')return 14;
 keyboard_decode(&d,0x2A);
 uint8_t punctuation[]={0x03,0x0C,0x0D,0x1A,0x1B,0x27,0x28,0x29,0x2B,0x33,0x34};
 const char expected[]="@_+{}:\"~|<>";
 for(uint32_t i=0;i<sizeof(punctuation);i++)if(keyboard_decode(&d,punctuation[i])!=expected[i])return 15;
 if(keyboard_decode(&d,0x1C)!='\n'||keyboard_decode(&d,0x0E)!='\b')return 16;
 uint8_t arrows[]={0x4B,0x4D,0x47,0x4F,0x53};
 char codes[]={AURORA_KEY_LEFT,AURORA_KEY_RIGHT,AURORA_KEY_HOME,AURORA_KEY_END,AURORA_KEY_DELETE};
 for(uint32_t i=0;i<5;i++){keyboard_decode(&d,0xE0);if(keyboard_decode(&d,arrows[i])!=codes[i])return 17;keyboard_decode(&d,0xE0);if(keyboard_decode(&d,arrows[i]|0x80))return 18;}
 d=(keyboard_decoder_t){0};keyboard_decode(&d,0x1D);
 uint8_t ctrl_scans[]={0x1E,0x2E,0x12,0x26};
 char ctrl_codes[]={AURORA_CTRL_A,AURORA_CTRL_C,AURORA_CTRL_E,AURORA_CTRL_L};
 for(uint32_t i=0;i<4;i++)if(keyboard_decode(&d,ctrl_scans[i])!=ctrl_codes[i])return 19;
 if(keyboard_decode(&d,0x16)||keyboard_decode(&d,0x11)||keyboard_decode(&d,0x02))return 20;
 keyboard_decode(&d,0x2A);keyboard_decode(&d,0x3A);
 if(keyboard_decode(&d,0x2E)!=AURORA_CTRL_C||keyboard_decode(&d,0xAE))return 21;
 keyboard_decode(&d,0xE0);keyboard_decode(&d,0x1D);keyboard_decode(&d,0x9D);
 if(d.left_ctrl||!d.right_ctrl||keyboard_decode(&d,0x26)!=AURORA_CTRL_L)return 22;
 keyboard_decode(&d,0xE0);keyboard_decode(&d,0x9D);
 if(d.right_ctrl||keyboard_decode(&d,0x2E)!='c')return 23;
 d=(keyboard_decoder_t){0};keyboard_decode(&d,0xE0);keyboard_decode(&d,0x1D);
 keyboard_decode(&d,0x1D);keyboard_decode(&d,0xE0);keyboard_decode(&d,0x9D);
 if(!d.left_ctrl||d.right_ctrl||keyboard_decode(&d,0x12)!=AURORA_CTRL_E)return 24;
 keyboard_decode(&d,0x9D);if(keyboard_decode(&d,0x12)!='e')return 25;
 d=(keyboard_decoder_t){0};for(uint32_t i=0;i<6;i++)keyboard_decode(&d,pause[i]);
 if(d.left_ctrl||d.right_ctrl)return 26;
 return 0;
}
