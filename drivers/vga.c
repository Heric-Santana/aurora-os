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
static uint32_t pointer_cell;
static uint16_t pointer_saved;
static int pointer_active,pointer_drawn;
static void pointer_hide(void){if(pointer_drawn){VGA[pointer_cell]=pointer_saved;pointer_drawn=0;}}
static void pointer_show(void){if(pointer_active&&!pointer_drawn){pointer_saved=VGA[pointer_cell];VGA[pointer_cell]=(pointer_saved&0xFFu)|((pointer_saved&0x7000u)==0x2000u?0x7F00u:0x2F00u);pointer_drawn=1;}}
int terminal_pointer(uint32_t column,uint32_t line,uint32_t enabled){
    if(column>=80u||line>=25u||enabled>1u)return 0;
    pointer_hide();pointer_cell=line*80u+column;pointer_active=(int)enabled;pointer_show();return 1;
}
int terminal_draw(uint32_t column,uint32_t line,uint32_t attribute,const char*text,uint32_t count){
    if(column>=80u||line>=25u||attribute>0x7Fu||count>80u-column||(!text&&count))return 0;
    for(uint32_t i=0;i<count;i++)if((uint8_t)text[i]<32u||(uint8_t)text[i]>126u)return 0;
    pointer_hide();for(uint32_t i=0;i<count;i++)VGA[line*80u+column+i]=((uint16_t)attribute<<8)|(uint8_t)text[i];pointer_show();return 1;
}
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
static void backspace_raw(void){
    if(col>0)--col;else if(row>0){--row;col=79;}else return;
    VGA[row*80+col]=((uint16_t)color<<8)|' ';
}
static void putc_raw(char c){
    if(c=='\n'){col=0;next_row();return;}
    if(c=='\r'){col=0;return;}
    if(c=='\b'){backspace_raw();return;}
    VGA[row*80+col]=((uint16_t)color<<8)|(uint8_t)c;
    if(++col>=80){col=0;next_row();}
}
void terminal_clear(void){pointer_hide();row=col=0;for(size_t i=0;i<80*25;++i)VGA[i]=((uint16_t)color<<8)|' ';cursor_position=0xFFFFu;pointer_show();update_cursor();}
void terminal_init(void){pointer_active=pointer_drawn=0;outb(0x3D4,0x0A);outb(0x3D5,14);outb(0x3D4,0x0B);outb(0x3D5,15);terminal_clear();}
void terminal_putc(char c){pointer_hide();putc_raw(c);pointer_show();update_cursor();}
void terminal_backspace(void){
    pointer_hide();backspace_raw();pointer_show();update_cursor();
}
void terminal_write(const char*s){pointer_hide();while(*s)putc_raw(*s++);pointer_show();update_cursor();}
void terminal_write_hex(uint32_t v){pointer_hide();static const char h[]="0123456789ABCDEF";putc_raw('0');putc_raw('x');for(int i=7;i>=0;--i)putc_raw(h[(v>>(i*4))&0xF]);pointer_show();update_cursor();}
void terminal_write_dec(uint32_t v){pointer_hide();char b[11];int i=0;if(!v)putc_raw('0');else{while(v){b[i++]='0'+(v%10);v/=10;}while(i)putc_raw(b[--i]);}pointer_show();update_cursor();}
