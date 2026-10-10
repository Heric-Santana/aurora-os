#include "../userland/include/waitargs.h"
int main(void){
 const char*valid[]={"1"," 42 ","42 0","42 60000","4294967295 20","00042 00020"};
 const uint32_t pids[]={1,42,42,42,0xFFFFFFFFu,42},times[]={0,0,0,60000,20,20};
 for(uint32_t i=0;i<6;i++){uint32_t pid=7,timeout=8;if(!aurora_wait_arguments(valid[i],&pid,&timeout)||pid!=pids[i]||timeout!=times[i])return 1;}
 const char*invalid[]={""," ","0","-1","+1","1x","1 60001","1 -1","1 2 3","4294967296","1 4294967296","1 20ms","1\t20"};
 for(uint32_t i=0;i<13;i++){uint32_t pid=7,timeout=8;if(aurora_wait_arguments(invalid[i],&pid,&timeout)||pid!=7||timeout!=8)return 2;}
 return 0;
}
