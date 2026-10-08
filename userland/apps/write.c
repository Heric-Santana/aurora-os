#include <aurora.h>
int main(void){
 static const char text[]="Written by native Aurora C userland.\n";
 int n=aurora_write_file("/NATIVE.TXT",text,sizeof(text)-1);
 if(n<0){aurora_puts("write: failed\n");return 1;}
 aurora_puts("write: /NATIVE.TXT created\n");return 0;
}
