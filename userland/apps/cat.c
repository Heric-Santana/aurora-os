#include <aurora.h>
static char buffer[4096];
int main(int argc,char**argv){
 const char*path=argc>1?argv[1]:"/HELLO.TXT";
 int fd=aurora_open(path);if(fd<0){aurora_puts("cat: cannot open file\n");return 1;}
 int n=aurora_read(fd,buffer,sizeof(buffer)-1);if(n<0){aurora_close(fd);aurora_puts("cat: read failed\n");return 1;}
 buffer[n]=0;aurora_puts(buffer);aurora_close(fd);return 0;
}
