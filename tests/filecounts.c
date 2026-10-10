#include <filecounts.h>
#include <string.h>
int main(void){
 const uint8_t text[]="  one\ttwo\r\nthree\vfour\ffive ";
 for(uint32_t chunk=1;chunk<=sizeof(text);chunk++){
  aurora_filecounts_t c={0};
  for(uint32_t pos=0;pos<sizeof(text)-1;){uint32_t n=sizeof(text)-1-pos;if(n>chunk)n=chunk;filecounts_feed(&c,text+pos,n);pos+=n;}
  if(c.lines!=1||c.words!=5||c.bytes!=sizeof(text)-1||c.in_word)return 1;
 }
 aurora_filecounts_t c={0};char out[34];
 if(filecounts_format(out,sizeof(out),&c)!=6||strcmp(out,"0 0 0\n"))return 2;
 uint8_t binary[]={0,1,255,10,9,65};filecounts_feed(&c,binary,sizeof(binary));
 if(c.lines!=1||c.words!=2||c.bytes!=6||!c.in_word)return 3;
 if(filecounts_format(out,sizeof(out),&c)!=6||strcmp(out,"1 2 6\n"))return 4;
 c=(aurora_filecounts_t){0};uint8_t large[5600];
 for(uint32_t i=0;i<sizeof(large);i++)large[i]=(uint8_t)"one two\n"[i%8];
 for(uint32_t pos=0;pos<sizeof(large);){uint32_t n=sizeof(large)-pos;if(n>257)n=257;filecounts_feed(&c,large+pos,n);pos+=n;}
 if(c.lines!=700||c.words!=1400||c.bytes!=5600)return 5;
 if(filecounts_format(out,sizeof(out),&c)!=14||strcmp(out,"700 1400 5600\n"))return 6;
 c=(aurora_filecounts_t){0xFFFFFFFFu,0xFFFFFFFFu,0xFFFFFFFFu,0};
 if(filecounts_format(out,sizeof(out),&c)!=33||strcmp(out,"4294967295 4294967295 4294967295\n"))return 7;
 memset(out,'x',sizeof(out));if(filecounts_format(out,33,&c)||out[0]!='x'||out[33]!='x')return 8;
 if(filecounts_format(0,34,&c)||filecounts_format(out,34,0))return 9;
 c=(aurora_filecounts_t){0};filecounts_feed(&c,(const uint8_t*)"tail",4);
 filecounts_feed(&c,0,0);if(c.lines||c.words!=1||c.bytes!=4)return 10;
 return 0;
}
