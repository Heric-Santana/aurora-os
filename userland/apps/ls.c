#include <aurora.h>
static char buffer[2048];
int main(int argc,char**argv){const char*p=argc>1?argv[1]:"/";int n=aurora_readdir(p,buffer,sizeof(buffer)-1);if(n<0){aurora_puts("ls: failed\n");return 1;}buffer[n]=0;aurora_puts(buffer);return 0;}
