#include <history.h>
#include <string.h>
int main(void){
 aurora_history_t h={0};char line[128]="echo draft";
 if(history_move(&h,1,line)||history_at(&h,0))return 1;
 history_push(&h,"");history_push(&h,"pwd");history_push(&h,"pwd");history_push(&h,"ls");
 if(h.count!=2||strcmp(history_move(&h,1,line),"ls"))return 2;
 if(strcmp(history_move(&h,1,"ls"),"pwd")||strcmp(history_move(&h,1,"pwd"),"pwd"))return 3;
 if(strcmp(history_move(&h,0,"pwd"),"ls")||strcmp(history_move(&h,0,"ls"),"echo draft")||history_move(&h,0,line))return 4;
 history_push(&h,line);line[0]='X';if(strcmp(history_at(&h,2),"echo draft"))return 5;
 const char*commands[]={"a","b","c","d","e","f","g","h","i"};
 for(uint32_t i=0;i<9;i++)history_push(&h,commands[i]);
 if(h.count!=8||strcmp(history_at(&h,0),"b")||strcmp(history_at(&h,7),"i")||history_at(&h,8))return 6;
 for(uint32_t i=0;i<12;i++)history_move(&h,1,"fresh");
 if(h.browse!=8||strcmp(history_move(&h,1,"b"),"b"))return 7;
 for(uint32_t i=0;i<8;i++)history_move(&h,0,"");
 if(h.browse||strcmp(h.draft,"fresh"))return 8;
 char longline[256];memset(longline,'x',255);longline[255]=0;history_push(&h,longline);
 if(strlen(history_at(&h,7))!=127||h.browse)return 9;
 return 0;
}
