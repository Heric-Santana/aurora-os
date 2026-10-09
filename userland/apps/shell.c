#include <aurora.h>
static char line[128];
static int running=1;
static int starts(const char*a,const char*b){while(*b&&*a==*b){a++;b++;}return *b==0;}
static int same(const char*a,const char*b){while(*a&&*b&&*a==*b){a++;b++;}return *a==0&&*b==0;}
static void cat(const char*p){char b[256];int fd=aurora_open(p);if(fd<0){aurora_puts("cat: file not found\n");return;}for(;;){int n=aurora_read(fd,b,sizeof(b)-1);if(n<=0)break;b[n]=0;aurora_puts(b);}aurora_close(fd);aurora_puts("\n");}
static void run(char*cmd){
 if(same(cmd,"exit")){running=0;return;}
 if(same(cmd,"help")){aurora_puts("help echo ls pwd cd cat touch mkdir write rm rmdir exec exit\n");return;}
 if(same(cmd,"pwd")){char p[128];if(aurora_getcwd(p,sizeof(p))<0)aurora_puts("pwd failed\n");else{aurora_puts(p);aurora_puts("\n");}return;}
 if(starts(cmd,"echo ")){aurora_puts(cmd+5);aurora_puts("\n");return;}
 if(same(cmd,"ls")||starts(cmd,"ls ")){char out[1024],cwd[128];const char*p=cmd+2;while(*p==' ')p++;if(!*p){if(aurora_getcwd(cwd,sizeof(cwd))<0){aurora_puts("ls failed\n");return;}p=cwd;}int n=aurora_readdir(p,out,sizeof(out)-1);if(n<0)aurora_puts("ls failed\n");else{out[n]=0;aurora_puts(out);}return;}
 if(starts(cmd,"cd ")){if(aurora_chdir(cmd+3)<0)aurora_puts("cd failed\n");return;}
 if(starts(cmd,"cat ")){cat(cmd+4);return;}
 if(starts(cmd,"touch ")){if(aurora_touch(cmd+6)<0)aurora_puts("touch failed\n");return;}
 if(starts(cmd,"mkdir ")){if(aurora_mkdir(cmd+6)<0)aurora_puts("mkdir failed\n");return;}
 if(starts(cmd,"rm ")){if(aurora_unlink(cmd+3)<0)aurora_puts("rm failed\n");return;}
 if(starts(cmd,"rmdir ")){if(aurora_rmdir(cmd+6)<0)aurora_puts("rmdir failed\n");return;}
 if(starts(cmd,"write ")){char*p=cmd+6;while(*p&&*p!=' ')p++;if(!*p){aurora_puts("usage: write <file> <text>\n");return;}*p++=0;if(aurora_write_file(cmd+6,p,aurora_strlen(p))<0)aurora_puts("write failed\n");return;}
 if(same(cmd,"exec")||starts(cmd,"exec ")){char*p=cmd+4;while(*p==' ')p++;if(!*p){aurora_puts("usage: exec <program> [args]\n");return;}char*a=p;while(*a&&*a!=' ')a++;if(*a){*a++=0;while(*a==' ')a++;}else a=0;int pid=aurora_spawn(p,a);if(pid<0){aurora_puts("exec failed\n");return;}int status=0,result;do{result=aurora_wait(pid,&status);}while(result==0);if(result<0)aurora_puts("exec: wait failed\n");else if(status!=0)aurora_puts("exec: program failed\n");return;}
 if(cmd[0])aurora_puts("unknown command; type help\n");
}
int main(void){
 if(aurora_console_mode(1)<0){aurora_puts("shell: console busy\n");return 1;}aurora_puts("\nAurora Ring3 Shell ready. Type help.\naurora$ ");
 uint32_t n=0;
 while(running){char ch;if(aurora_console_read(&ch)<=0)continue;if(ch=='\n'){aurora_puts("\n");line[n]=0;run(line);n=0;if(running)aurora_puts("aurora$ ");}else if(ch=='\b'){if(n){n--;aurora_puts("\b \b");}}else if(ch>=' '&&n+1<sizeof(line)){line[n++]=ch;char s[2]={ch,0};aurora_puts(s);}}
 aurora_console_mode(0);aurora_puts("Leaving Ring3 shell.\n");return 0;
}
