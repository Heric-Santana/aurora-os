#include <stdint.h>
#define AURORA_IO_H
static uint8_t index_port,crtc[32];
static void outb(uint16_t port,uint8_t value){if(port==0x3D4)index_port=value;else if(port==0x3D5&&index_port<32)crtc[index_port]=value;}
static uint16_t hardware_cursor(void){return (uint16_t)((uint16_t)crtc[0x0E]<<8)|crtc[0x0F];}
static volatile uint16_t screen[80*25];
#define AURORA_VGA_BUFFER screen
#include "../drivers/vga.c"
static int blank_row(uint32_t r){for(uint32_t c=0;c<80;c++)if(screen[r*80+c]!=0x0F20u)return 0;return 1;}
int main(void){
 terminal_init();
 if(hardware_cursor()||crtc[0x0A]!=14||crtc[0x0B]!=15)return 12;
 for(uint32_t i=0;i<25;i++){terminal_putc((char)('A'+i));terminal_putc('\n');}
 if(row!=24||col!=0||!blank_row(24))return 1;
 if(hardware_cursor()!=1920u)return 13;
 for(uint32_t i=0;i<24;i++)if(screen[i*80]!=(uint16_t)(0x0F00u+'B'+i))return 2;
 terminal_write("Z\n");
 if(screen[0]!=0x0F43u||screen[23*80]!=0x0F5Au||!blank_row(24))return 3;
 terminal_clear();
 for(uint32_t r=0;r<25;r++)for(uint32_t c=0;c<80;c++)terminal_putc((char)('A'+r));
 if(row!=24||col!=0||!blank_row(24))return 4;
 for(uint32_t r=0;r<24;r++)for(uint32_t c=0;c<80;c++)if(screen[r*80+c]!=(uint16_t)(0x0F00u+'B'+r))return 5;
 terminal_write("new");if(row!=24||col!=3||screen[24*80]!=0x0F6Eu)return 6;
 terminal_write("\b \b");if(col!=2||screen[24*80+2]!=0x0F20u)return 7;
 terminal_write("\rX");if(col!=1||screen[24*80]!=0x0F58u)return 8;
 terminal_clear();terminal_backspace();if(row||col||!blank_row(0))return 9;
 for(uint32_t i=0;i<80;i++)terminal_putc('x');
 terminal_putc('\b');if(row!=0||col!=79||screen[79]!=0x0F20u)return 10;
 if(hardware_cursor()!=79u)return 14;
 /* Repeated scrolling must preserve attributes and remain within the buffer. */
 terminal_clear();color=0x1Eu;
 for(uint32_t i=0;i<100;i++){terminal_putc('Q');terminal_putc('\n');}
 if(row!=24||col||screen[0]!=0x1E51u||screen[23*80]!=0x1E51u||screen[24*80]!=0x1E20u)return 11;
 if(hardware_cursor()!=1920u)return 15;
 terminal_clear();terminal_write_hex(0x1234);terminal_write_dec(0);terminal_write_dec(25);
 if(hardware_cursor()!=13u)return 16;
 terminal_clear();if(hardware_cursor())return 17;
 if(!terminal_move(79)||hardware_cursor()!=79u||!terminal_move(1)||hardware_cursor()!=80u)return 18;
 if(!terminal_move(-80)||hardware_cursor()||terminal_move(-1)||terminal_move((int32_t)0x80000000u))return 19;
 if(!terminal_move(1999)||hardware_cursor()!=1999u||terminal_move(1)||hardware_cursor()!=1999u)return 20;
 terminal_set_color(0x0Au);terminal_clear();terminal_write("Aurora");
 if(screen[0]!=0x0A41u||screen[5]!=0x0A61u||hardware_cursor()!=6u)return 21;
 terminal_set_color(0x0Fu);terminal_write(" OS");
 if(screen[6]!=0x0F20u||screen[7]!=0x0F4Fu||screen[0]!=0x0A41u||hardware_cursor()!=9u)return 22;
 terminal_set_color(0x0F);terminal_clear();terminal_write("AB");
 if(!terminal_pointer(0,0,1)||screen[0]!=0x2F41u||hardware_cursor()!=2u)return 23;
 if(terminal_pointer(80,0,1)||terminal_pointer(0,25,1)||terminal_pointer(0,0,2)||screen[0]!=0x2F41u)return 24;
 if(!terminal_pointer(1,0,1)||screen[0]!=0x0F41u||screen[1]!=0x2F42u)return 25;
 terminal_write("\rXY");if(screen[0]!=0x0F58u||screen[1]!=0x2F59u)return 26;
 terminal_pointer(0,0,0);if(screen[1]!=0x0F59u)return 27;
 terminal_pointer(0,24,1);terminal_move(1920-(int32_t)hardware_cursor());terminal_write("Z\n");
 if(screen[23*80]!=0x0F5Au||screen[24*80]!=0x2F20u)return 28;
 terminal_clear();terminal_pointer(0,0,0);if(screen[24*80]!=0x0F20u)return 29;
 terminal_write_hex(0x1234);terminal_pointer(3,0,1);terminal_write("\r\b");terminal_pointer(0,0,0);
 if(screen[3]!=0x0F30u)return 30;
 terminal_clear();terminal_pointer(2,0,1);terminal_write_hex(0x1234);terminal_write_dec(0);terminal_pointer(0,0,0);
 if(screen[2]!=0x0F30u||screen[6]!=0x0F31u||screen[10]!=0x0F30u)return 31;
 terminal_clear();terminal_write("AB");terminal_pointer(0,0,1);
 if(!terminal_draw(0,0,0x1F,"Z",1)||screen[0]!=0x2F5Au||hardware_cursor()!=2u)return 32;
 terminal_pointer(1,0,1);if(screen[0]!=0x1F5Au||screen[1]!=0x2F42u)return 33;
 if(terminal_draw(79,24,15,"XY",2)||terminal_draw(0,0,0x80,"X",1)||terminal_draw(0,0,15,"\n",1)||terminal_draw(0,0,15,0,1))return 34;
 if(!terminal_draw(79,24,15,"Q",1)||screen[1999]!=0x0F51u||hardware_cursor()!=2u)return 35;
 terminal_pointer(0,0,0);if(screen[1]!=0x0F42u)return 36;
 return 0;
}
