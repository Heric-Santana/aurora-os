#include <filecompare.h>
typedef struct{const uint8_t*data;uint32_t size,pos,chunk;int fail;} source_t;
static int32_t read_source(void*ctx,uint8_t*out,uint32_t cap){
 source_t*s=ctx;if(s->fail&&s->pos>=256)return -1;
 uint32_t n=s->size-s->pos;if(n>cap)n=cap;if(n>s->chunk)n=s->chunk;
 for(uint32_t i=0;i<n;i++)out[i]=s->data[s->pos++];
 return (int32_t)n;
}
static int check(const uint8_t*a,uint32_t an,const uint8_t*b,uint32_t bn,uint32_t ac,uint32_t bc,int fail,int expected,uint32_t expected_offset){
 source_t left={a,an,0,ac,0},right={b,bn,0,bc,fail};uint32_t offset=999;
 return filecompare_stream(read_source,&left,&right,&offset)==expected&&(expected<0||offset==expected_offset);
}
int main(void){
 uint8_t a[5001],b[5001];for(uint32_t i=0;i<5001;i++)a[i]=b[i]=(uint8_t)(i%251);
 if(!check(a,5001,b,5001,256,7,0,0,5001))return 1;
 if(!check(a,5001,b,5001,1,256,0,0,5001))return 2;
 b[256]^=1;if(!check(a,5001,b,5001,256,256,0,1,256))return 3;b[256]^=1;
 b[0]^=1;if(!check(a,5001,b,5001,3,7,0,1,0))return 4;b[0]^=1;
 if(!check(a,5000,b,5001,256,5,0,1,5000))return 5;
 if(!check(a,5001,b,5000,5,256,0,1,5000))return 6;
 if(!check(a,0,b,0,256,256,0,0,0))return 7;
 if(!check(a,0,b,1,256,256,0,1,0))return 8;
 if(!check(a,5001,b,5001,256,256,1,-1,0))return 9;
 b[5000]^=1;if(!check(a,5001,b,5001,13,11,0,1,5000))return 10;
 return 0;
}
