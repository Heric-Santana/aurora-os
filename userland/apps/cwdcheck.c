#include <aurora.h>
static int cwd_is(const char*expected){char p[128];return aurora_getcwd(p,sizeof(p))>0&&aurora_streq(p,expected);}
int main(int argc,char**argv){
 if(!cwd_is("/docs"))return 1;
 if(argc>1&&aurora_streq(argv[1],"child")){
  if(aurora_chdir("..")<0||!cwd_is("/"))return 2;
  int fd=aurora_open("HELLO.TXT");if(fd<0)return 3;aurora_close(fd);
  return 0;
 }
 int pid=aurora_spawn("/BIN/CWDCHECK.ELF","child");if(pid<0)return 4;
 int status=0,r;do{r=aurora_wait(pid,&status);}while(r==0);
 if(r<0||status||!cwd_is("/docs"))return 5;
 int fd=aurora_open("NOTE.TXT");if(fd<0)return 6;aurora_close(fd);
 aurora_syscall3(2,0x41555233u,0,0);
 return 0;
}
