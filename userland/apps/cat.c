#include <aurora.h>
static char buffer[4096];
int main(void){
 int fd=aurora_open("/HELLO.TXT");
 if(fd<0){aurora_puts("cat: cannot open /HELLO.TXT\n");return 1;}
 int n=aurora_read(fd,buffer,sizeof(buffer)-1);
 if(n<0){aurora_close(fd);aurora_puts("cat: read failed\n");return 1;}
 buffer[n]=0;aurora_puts(buffer);aurora_close(fd);return 0;
}
