#include <aurora.h>
static char text[512];
int main(int argc,char**argv){
 if(argc<3){aurora_puts("usage: write <file> <text>\n");return 1;}
 uint32_t n=0;for(int i=2;i<argc;i++){const char*s=argv[i];while(*s&&n+1<sizeof(text))text[n++]=*s++;if(i+1<argc&&n+1<sizeof(text))text[n++]=' ';}
 if(n+1<sizeof(text))text[n++]='\n';
 int r=aurora_write_file(argv[1],text,n);if(r<0){aurora_puts("write: failed\n");return 1;}aurora_puts("write: file created\n");return 0;
}
