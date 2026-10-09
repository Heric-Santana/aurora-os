#include <stdint.h>
static volatile uint16_t screen[80*25];
#define AURORA_VGA_BUFFER screen
#include "../drivers/vga.c"
static int blank_row(uint32_t r){for(uint32_t c=0;c<80;c++)if(screen[r*80+c]!=0x0F20u)return 0;return 1;}
int main(void){
 terminal_init();
 for(uint32_t i=0;i<25;i++){terminal_putc((char)('A'+i));terminal_putc('\n');}
 if(row!=24||col!=0||!blank_row(24))return 1;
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
 /* Repeated scrolling must preserve attributes and remain within the buffer. */
 terminal_clear();color=0x1Eu;
 for(uint32_t i=0;i<100;i++){terminal_putc('Q');terminal_putc('\n');}
 if(row!=24||col||screen[0]!=0x1E51u||screen[23*80]!=0x1E51u||screen[24*80]!=0x1E20u)return 11;
 return 0;
}
