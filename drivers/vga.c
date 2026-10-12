#include <stdint.h>
#include <stddef.h>
#include <aurora/terminal.h>
#include <aurora/io.h>

/* Tests supply a RAM buffer; production writes directly to VGA text memory. */
#ifndef AURORA_VGA_BUFFER
#define AURORA_VGA_BUFFER ((volatile uint16_t*)0xB8000)
#endif
static volatile uint16_t *const VGA=AURORA_VGA_BUFFER;
static size_t row,col;
static uint8_t color=0x0F;
void terminal_set_color(uint8_t attribute){color=attribute;}
static uint16_t cursor_position=0xFFFFu;
static void update_cursor(void){
    uint16_t position=(uint16_t)(row*80u+col);
    if(position==cursor_position)return;
    outb(0x3D4,0x0F);outb(0x3D5,(uint8_t)position);
    outb(0x3D4,0x0E);outb(0x3D5,(uint8_t)(position>>8));
    cursor_position=position;
}
int terminal_move(int32_t delta){
    if(delta<-1999||delta>1999)return 0;
    int32_t position=(int32_t)(row*80u+col)+delta;
    if(position<0||position>=2000)return 0;
    row=(size_t)position/80u;col=(size_t)position%80u;update_cursor();return 1;
}

static void next_row(void){
    if(++row<25)return;
    for(size_t i=0;i<80*24;i++)VGA[i]=VGA[i+80];
    for(size_t i=80*24;i<80*25;i++)VGA[i]=((uint16_t)color<<8)|' ';
    row=24;
}
static void putc_raw(char c){
    if(c=='\n'){col=0;next_row();return;}
    if(c=='\r'){col=0;return;}
    if(c=='\b'){terminal_backspace();return;}
    VGA[row*80+col]=((uint16_t)color<<8)|(uint8_t)c;
    if(++col>=80){col=0;next_row();}
}
void terminal_clear(void){row=col=0;for(size_t i=0;i<80*25;++i)VGA[i]=((uint16_t)color<<8)|' ';cursor_position=0xFFFFu;update_cursor();}
void terminal_init(void){outb(0x3D4,0x0A);outb(0x3D5,14);outb(0x3D4,0x0B);outb(0x3D5,15);terminal_clear();}
void terminal_putc(char c){putc_raw(c);update_cursor();}
void terminal_backspace(void){
    if(col>0)--col; else if(row>0){--row;col=79;} else return;
    VGA[row*80+col]=((uint16_t)color<<8)|' ';
    update_cursor();
}
void terminal_write(const char*s){while(*s)putc_raw(*s++);update_cursor();}
void terminal_write_hex(uint32_t v){static const char h[]="0123456789ABCDEF";terminal_write("0x");for(int i=7;i>=0;--i)putc_raw(h[(v>>(i*4))&0xF]);update_cursor();}
void terminal_write_dec(uint32_t v){char b[11];int i=0;if(!v){terminal_putc('0');return;}while(v){b[i++]='0'+(v%10);v/=10;}while(i)putc_raw(b[--i]);update_cursor();}
