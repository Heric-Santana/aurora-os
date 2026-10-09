#include <aurora.h>
int main(int argc,char**argv){for(int i=1;i<argc;i++){aurora_puts(argv[i]);if(i+1<argc)aurora_puts(" ");}aurora_puts("\n");return 0;}
