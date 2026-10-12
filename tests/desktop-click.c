#include <desktop.h>
int main(void){
 if(desktop_click(0,1,2,5)!=DESKTOP_TERMINAL||desktop_click(0,1,17,8)!=DESKTOP_FILES||desktop_click(0,1,8,11)!=DESKTOP_SYSTEM)return 1;
 if(desktop_click(1,1,8,8)||desktop_click(1,0,8,8)||desktop_click(0,2,8,8))return 2;
 if(desktop_click(0,1,1,8)||desktop_click(0,1,18,8)||desktop_click(0,1,8,7)||desktop_click(0,1,0xFFFFFFFFu,8))return 3;
 if(desktop_click(2,3,8,8)!=DESKTOP_FILES)return 4;
 return 0;
}
