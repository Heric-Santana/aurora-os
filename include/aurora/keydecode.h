#ifndef AURORA_KEYDECODE_H
#define AURORA_KEYDECODE_H
#include <stdint.h>
#define AURORA_KEY_UP 0x11
#define AURORA_KEY_DOWN 0x12
#define AURORA_KEY_LEFT 0x13
#define AURORA_KEY_RIGHT 0x14
#define AURORA_KEY_HOME 0x15
#define AURORA_KEY_END 0x16
#define AURORA_KEY_DELETE 0x17
#define AURORA_CTRL_A 0x01
#define AURORA_CTRL_C 0x03
#define AURORA_CTRL_E 0x05
#define AURORA_CTRL_L 0x0C
typedef struct{uint8_t extended,pause_left,left_shift,right_shift,caps,caps_down,left_ctrl,right_ctrl;} keyboard_decoder_t;
static const char keymap[128]={
 [0x02]='1',[0x03]='2',[0x04]='3',[0x05]='4',[0x06]='5',[0x07]='6',[0x08]='7',[0x09]='8',[0x0A]='9',[0x0B]='0',
 [0x0C]='-',[0x0D]='=',[0x0E]='\b',[0x0F]='\t',[0x10]='q',[0x11]='w',[0x12]='e',[0x13]='r',[0x14]='t',[0x15]='y',[0x16]='u',[0x17]='i',[0x18]='o',[0x19]='p',[0x1A]='[',[0x1B]=']',[0x1C]='\n',
 [0x1E]='a',[0x1F]='s',[0x20]='d',[0x21]='f',[0x22]='g',[0x23]='h',[0x24]='j',[0x25]='k',[0x26]='l',[0x27]=';',[0x28]='\'',[0x29]='`',
 [0x2B]='\\',[0x2C]='z',[0x2D]='x',[0x2E]='c',[0x2F]='v',[0x30]='b',[0x31]='n',[0x32]='m',[0x33]=',',[0x34]='.',[0x35]='/',[0x39]=' '
};
static const char shifted[128]={
 [0x02]='!',[0x03]='@',[0x04]='#',[0x05]='$',[0x06]='%',[0x07]='^',[0x08]='&',[0x09]='*',[0x0A]='(',[0x0B]=')',
 [0x0C]='_',[0x0D]='+',[0x1A]='{',[0x1B]='}',[0x27]=':',[0x28]='"',[0x29]='~',[0x2B]='|',[0x33]='<',[0x34]='>',[0x35]='?'
};
static inline char keyboard_decode(keyboard_decoder_t*d,uint8_t scan){
 if(d->pause_left){d->pause_left--;return 0;}
 if(scan==0xE1){d->extended=0;d->pause_left=5;return 0;}
 if(scan==0xE0){d->extended=1;return 0;}
 uint8_t extended=d->extended;d->extended=0;
 if(extended){
  if((scan&0x7Fu)==0x1D){d->right_ctrl=(scan&0x80u)?0:1;return 0;}
  if(scan&0x80)return 0;
  if(scan==0x48)return AURORA_KEY_UP;
  if(scan==0x50)return AURORA_KEY_DOWN;
  if(scan==0x4B)return AURORA_KEY_LEFT;
  if(scan==0x4D)return AURORA_KEY_RIGHT;
  if(scan==0x47)return AURORA_KEY_HOME;
  if(scan==0x4F)return AURORA_KEY_END;
  if(scan==0x53)return AURORA_KEY_DELETE;
  if(scan==0x1C)return '\n';
  if(scan==0x35)return '/';
  return 0;
 }
 uint8_t key=scan&0x7Fu,released=scan&0x80u;
 if(key==0x1D){d->left_ctrl=released?0:1;return 0;}
 if(key==0x2A){d->left_shift=released?0:1;return 0;}
 if(key==0x36){d->right_shift=released?0:1;return 0;}
 if(key==0x3A){if(released)d->caps_down=0;else{if(!d->caps_down)d->caps^=1u;d->caps_down=1;}return 0;}
 if(released)return 0;
 char ch=keymap[key];uint8_t shift=d->left_shift||d->right_shift;
 if(d->left_ctrl||d->right_ctrl){
  /* Emit supported shortcuts only: other control bytes overlap navigation events. */
  if(ch=='a')return AURORA_CTRL_A;
  if(ch=='c')return AURORA_CTRL_C;
  if(ch=='e')return AURORA_CTRL_E;
  if(ch=='l')return AURORA_CTRL_L;
  return 0;
 }
 if(ch>='a'&&ch<='z')return shift!=d->caps?(char)(ch-'a'+'A'):ch;
 return shift&&shifted[key]?shifted[key]:ch;
}
#endif
