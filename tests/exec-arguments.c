#include <string.h>
#include "../userland/include/execargs.h"
int main(void){
 struct{const char*input;const char*program;const char*args;uint32_t timeout;}valid[]={
  {"/bin/a.elf","/bin/a.elf",0,0},{" /bin/a.elf  one two","/bin/a.elf","one two",0},
  {"-t 1 /bin/a.elf","/bin/a.elf",0,1},{"-t 60000 /bin/a.elf hi","/bin/a.elf","hi",60000},
  {"-t 00020 /bin/a.elf   ","/bin/a.elf",0,20},{"-thing","-thing",0,0}
 };
 for(uint32_t i=0;i<sizeof(valid)/sizeof(valid[0]);i++){
  char text[128];strcpy(text,valid[i].input);aurora_exec_args_t a;
  if(!aurora_exec_arguments(text,1,&a)||strcmp(a.program,valid[i].program)||a.timeout_ms!=valid[i].timeout||
     (valid[i].args?(!a.args||strcmp(a.args,valid[i].args)):a.args!=0))return 1;
 }
 const char*invalid[]={""," ","-t","-t 0 a","-t 60001 a","-t 4294967296 a","-t -1 a","-t 20ms a","-t 20","-t 20   ","-t +1 a"};
 for(uint32_t i=0;i<sizeof(invalid)/sizeof(invalid[0]);i++){
  char text[128];strcpy(text,invalid[i]);aurora_exec_args_t a={0,0,99};
  if(aurora_exec_arguments(text,1,&a)||a.program||a.args||a.timeout_ms!=99||strcmp(text,invalid[i]))return 2;
 }
 char background[]="-t 20 a";aurora_exec_args_t a;
 if(aurora_exec_arguments(background,0,&a))return 3;
 char plain[]="a arg";if(!aurora_exec_arguments(plain,0,&a)||strcmp(a.program,"a")||strcmp(a.args,"arg"))return 4;
 return 0;
}
