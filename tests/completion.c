#include <completion.h>
#include <string.h>
static aurora_editor_t input(const char*s,unsigned cursor){
 aurora_editor_t e={0};strcpy(e.text,s);e.length=strlen(s);e.cursor=cursor;return e;
}
int main(void){
 aurora_editor_t e=input("pw",2);
 if(line_complete(&e)!=1||strcmp(e.text,"pwd")||e.cursor!=3)return 1;
 e=input("he",2);if(line_complete(&e)||strcmp(e.text,"he"))return 2;
 e=input("hel",3);if(line_complete(&e)!=1||strcmp(e.text,"help"))return 3;
 e=input("c",1);if(line_complete(&e)||strcmp(e.text,"c"))return 4;
 e=input("rm",2);if(line_complete(&e)||strcmp(e.text,"rm"))return 5;
 e=input("ca /docs/note.txt",2);
 if(line_complete(&e)!=1||strcmp(e.text,"cat /docs/note.txt")||e.cursor!=3)return 6;
 e=input("echo pw",7);if(line_complete(&e)||strcmp(e.text,"echo pw"))return 7;
 e=input("pwd",1);if(line_complete(&e)||strcmp(e.text,"pwd"))return 8;
 e=input("",0);if(line_complete(&e))return 9;
 e=input("unknown",7);if(line_complete(&e))return 10;
 e=input("pw ",2);memset(e.text+3,'a',124);e.text[127]=0;e.length=127;
 aurora_editor_t before=e;
 if(line_complete(&e)||memcmp(&e,&before,sizeof(e)))return 11;
 e.length=126;e.text[126]=0;
 if(line_complete(&e)!=1||e.length!=127||e.text[127]||e.cursor!=3||e.text[3]!=' ')return 12;
 int found=0;for(uint32_t i=0;i<AURORA_COMMAND_COUNT;i++)if(!strcmp(aurora_commands[i],"fg"))found=1;
 if(!found)return 13;
 e=input("f",1);if(line_complete(&e)||strcmp(e.text,"f"))return 14;
 e=input("fr",2);if(line_complete(&e)!=2||strcmp(e.text,"free"))return 15;
 e=input("jo",2);if(line_complete(&e)!=2||strcmp(e.text,"jobs"))return 16;
 return 0;
}
