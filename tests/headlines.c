#include <headlines.h>
#include <string.h>
int main(void){
 const uint8_t data[]="first\r\nsecond\nthird";
 for(uint32_t chunk=1;chunk<=sizeof(data);chunk++){
  uint32_t remaining=2,used=0;
  for(uint32_t pos=0;pos<sizeof(data)-1&&remaining;){uint32_t size=sizeof(data)-1-pos;if(size>chunk)size=chunk;used+=headlines_take(&remaining,data+pos,size);pos+=size;}
  if(remaining||used!=14)return 1;
 }
 uint32_t remaining=1;uint8_t longline[5001];memset(longline,'a',5000);longline[5000]='\n';
 uint32_t used=0;for(uint32_t pos=0;pos<sizeof(longline);){uint32_t n=sizeof(longline)-pos;if(n>256)n=256;used+=headlines_take(&remaining,longline+pos,n);pos+=n;}
 if(used!=5001||remaining)return 2;
 remaining=10;if(headlines_take(&remaining,data,sizeof(data)-1)!=sizeof(data)-1||remaining!=8)return 3;
 remaining=0;if(headlines_take(&remaining,0,0)||headlines_take(&remaining,data,sizeof(data)-1))return 4;
 remaining=1;uint8_t binary[]={0,255,10,65};if(headlines_take(&remaining,binary,4)!=3||remaining)return 5;
 remaining=3;const uint8_t blank[]="\n\n\nmore";if(headlines_take(&remaining,blank,7)!=3||remaining)return 6;
 return 0;
}
