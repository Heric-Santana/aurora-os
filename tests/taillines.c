#include <taillines.h>
#include <string.h>
static int check(const char*text,uint32_t wanted,const char*expected){
 uint32_t size=strlen(text);
 for(uint32_t chunk=1;chunk<=257;chunk++){
  aurora_taillines_t state={0};
  for(uint32_t pos=0;pos<size;){uint32_t n=size-pos;if(n>chunk)n=chunk;taillines_feed(&state,(const uint8_t*)text+pos,n);pos+=n;}
  uint32_t skip=taillines_skip(&state,wanted),start=0;
  while(start<size&&skip){uint32_t n=size-start;if(n>chunk)n=chunk;start+=taillines_start(&skip,(const uint8_t*)text+start,n);}
  if(skip||strcmp(text+start,expected))return 0;
 }
 return 1;
}
int main(void){
 if(!check("",10,""))return 1;
 if(!check("one\ntwo\nthree\n",2,"two\nthree\n"))return 2;
 if(!check("one\ntwo\nthree",1,"three"))return 3;
 if(!check("one\ntwo\n",10,"one\ntwo\n"))return 4;
 if(!check("\n\n\n",1,"\n"))return 5;
 if(!check("one\r\ntwo\r\n",1,"two\r\n"))return 6;
 char large[6007];memcpy(large,"first\n",6);memset(large+6,'a',6000);large[6006]=0;
 if(!check(large,1,large+6))return 7;
 if(!check("one",1,"one"))return 8;
 aurora_taillines_t state={0};uint8_t binary[]={0,255,10,65};taillines_feed(&state,binary,4);
 if(taillines_skip(&state,1)!=1||state.newlines!=1||state.last!=65)return 9;
 return 0;
}
