#include <hexline.h>
#include <string.h>
int main(void){
 char out[80];const uint8_t short_data[]={0,1,255,128,65,0};
 const char*short_expected="00000000  00 01 FF 80 41 00                               |....A.          |\n";
 if(aurora_hexline(out,sizeof(out),0,short_data,6)!=77u||strcmp(out,short_expected))return 1;
 const uint8_t full[]={32,33,48,65,90,97,122,126,127,128,255,0,10,13,9,31};
 const char*full_expected="FFFFFFFF  20 21 30 41 5A 61 7A 7E 7F 80 FF 00 0A 0D 09 1F | !0AZaz~........|\n";
 if(aurora_hexline(out,78,0xFFFFFFFFu,full,16)!=77u||strcmp(out,full_expected))return 2;
 out[0]='X';if(aurora_hexline(out,77,0,full,16)||out[0]!='X')return 3;
 if(aurora_hexline(out,80,0,full,0)||aurora_hexline(out,80,0,full,17)||aurora_hexline(out,80,0,0,1)||aurora_hexline(0,80,0,full,1))return 4;
 return 0;
}
