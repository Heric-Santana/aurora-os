#include <filechecksum.h>
#include <string.h>
typedef struct{const uint8_t*data;uint32_t size,pos,chunk;int fail;} source_t;
static int32_t read_source(void*ctx,uint8_t*out,uint32_t cap){
 source_t*s=ctx;if(s->fail&&s->pos>=256)return -1;
 uint32_t n=s->size-s->pos;if(n>cap)n=cap;if(n>s->chunk)n=s->chunk;
 for(uint32_t i=0;i<n;i++)out[i]=s->data[s->pos++];
 return (int32_t)n;
}
static int32_t bad_read(void*ctx,uint8_t*out,uint32_t cap){(void)ctx;(void)out;return (int32_t)cap+1;}
int main(void){
 if((crc32_feed(0xFFFFFFFFu,(const uint8_t*)"123456789",9)^0xFFFFFFFFu)!=0xCBF43926u)return 1;
 uint8_t data[5000];for(uint32_t i=0;i<5000;i++)data[i]=(uint8_t)(i%251);
 for(uint32_t chunk=1;chunk<=257;chunk++){
  source_t s={data,sizeof(data),0,chunk,0};uint32_t crc=0;
  if(filechecksum_stream(read_source,&s,&crc)||crc!=0xC1607408u)return 2;
 }
 source_t s={data,0,0,256,0};uint32_t crc=999;
 if(filechecksum_stream(read_source,&s,&crc)||crc)return 3;
 for(uint32_t i=0;i<256;i++)data[i]=(uint8_t)i;
 s=(source_t){data,256,0,7,0};if(filechecksum_stream(read_source,&s,&crc)||crc!=0x29058C73u)return 4;
 s=(source_t){data,5000,0,256,1};crc=123;
 if(filechecksum_stream(read_source,&s,&crc)!=-1||crc!=123)return 5;
 if(filechecksum_stream(bad_read,0,&crc)!=-1||crc!=123)return 6;
 char out[10];if(filechecksum_format(out,sizeof(out),0xCBF43926u)!=9||strcmp(out,"CBF43926\n"))return 7;
 if(filechecksum_format(out,sizeof(out),0)!=9||strcmp(out,"00000000\n"))return 8;
 memset(out,'x',sizeof(out));if(filechecksum_format(out,9,0)||out[0]!='x'||out[9]!='x')return 9;
 if(filechecksum_format(0,10,0))return 10;
 return 0;
}
