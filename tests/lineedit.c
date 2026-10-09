#include <lineedit.h>
#include <string.h>
int main(void){
 aurora_editor_t e={0};
 if(line_delete(&e)||!line_insert(&e,'p')||!line_insert(&e,'d'))return 1;
 e.cursor=1;if(!line_insert(&e,'w')||strcmp(e.text,"pwd")||e.cursor!=2)return 2;
 e.cursor=0;if(!line_insert(&e,'x')||strcmp(e.text,"xpwd"))return 3;
 e.cursor=0;if(!line_delete(&e)||strcmp(e.text,"pwd")||e.cursor)return 4;
 e.cursor=1;if(!line_delete(&e)||strcmp(e.text,"pd"))return 5;
 e.cursor=e.length;if(line_delete(&e)||strcmp(e.text,"pd"))return 6;
 e=(aurora_editor_t){0};for(uint32_t i=0;i<127;i++)if(!line_insert(&e,'a'))return 7;
 e.cursor=64;if(line_insert(&e,'b')||e.length!=127||e.cursor!=64||e.text[127])return 8;
 if(!line_delete(&e)||!line_insert(&e,'b')||e.text[64]!='b'||e.cursor!=65||e.length!=127||e.text[127])return 9;
 return 0;
}
