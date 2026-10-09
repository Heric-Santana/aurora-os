#ifndef AURORA_KEYDECODE_H
#define AURORA_KEYDECODE_H
#include <stdint.h>
#define AURORA_KEY_UP 0x11
#define AURORA_KEY_DOWN 0x12
typedef struct{uint8_t extended,pause_left;} keyboard_decoder_t;
static const char keymap[128]={
 [0x02]='1',[0x03]='2',[0x04]='3',[0x05]='4',[0x06]='5',[0x07]='6',[0x08]='7',[0x09]='8',[0x0A]='9',[0x0B]='0',
 [0x0C]='-',[0x0D]='=',[0x0E]='\b',[0x0F]='\t',[0x10]='q',[0x11]='w',[0x12]='e',[0x13]='r',[0x14]='t',[0x15]='y',[0x16]='u',[0x17]='i',[0x18]='o',[0x19]='p',[0x1A]='[',[0x1B]=']',[0x1C]='\n',
 [0x1E]='a',[0x1F]='s',[0x20]='d',[0x21]='f',[0x22]='g',[0x23]='h',[0x24]='j',[0x25]='k',[0x26]='l',[0x27]=';',
 [0x2B]='\\',[0x2C]='z',[0x2D]='x',[0x2E]='c',[0x2F]='v',[0x30]='b',[0x31]='n',[0x32]='m',[0x33]=',',[0x34]='.',[0x35]='/',[0x39]=' '
};
static inline char keyboard_decode(keyboard_decoder_t*d,uint8_t scan){
 if(d->pause_left){d->pause_left--;return 0;}
 if(scan==0xE1){d->extended=0;d->pause_left=5;return 0;}
 if(scan==0xE0){d->extended=1;return 0;}
 uint8_t extended=d->extended;d->extended=0;
 if(scan&0x80)return 0;
 if(extended){
  if(scan==0x48)return AURORA_KEY_UP;
  if(scan==0x50)return AURORA_KEY_DOWN;
  if(scan==0x1C)return '\n';
  if(scan==0x35)return '/';
  return 0;
 }
 return keymap[scan];
}
#endif
