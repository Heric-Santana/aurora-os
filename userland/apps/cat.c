#include <aurora.h>
static char buffer[512];
int main(int argc,char**argv){
 const char*path=argc>1?argv[1]:"/HELLO.TXT";
 int fd=aurora_open(path);if(fd<0){aurora_puts("cat: cannot open file\n");return 1;}
 for(;;){
  int n=aurora_read(fd,buffer,sizeof(buffer));
  if(n<0){aurora_close(fd);aurora_puts("cat: read failed\n");return 1;}
  if(!n)break;
  if(aurora_console_write(buffer,(uint32_t)n)!=n){aurora_close(fd);aurora_puts("cat: output failed\n");return 1;}
 }
 return aurora_close(fd)<0?1:0;
}
