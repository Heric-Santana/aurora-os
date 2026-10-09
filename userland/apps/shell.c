#include <aurora.h>
static char line[128];
static int running=1;
static int starts(const char*a,const char*b){while(*b&&*a==*b){a++;b++;}return *b==0;}
static void run(char*cmd){
 if(cmd[0]=='e'&&cmd[1]=='x'&&cmd[2]=='i'&&cmd[3]=='t'&&cmd[4]==0){running=0;return;}
 if(starts(cmd,"echo ")){aurora_puts(cmd+5);aurora_puts("\n");return;}
 if(starts(cmd,"ls")){char out[1024];const char*p=cmd[2]==' '?cmd+3:"/";int n=aurora_readdir(p,out,sizeof(out)-1);if(n<0)aurora_puts("ls failed\n");else{out[n]=0;aurora_puts(out);}return;}
 if(starts(cmd,"exec ")){char*p=cmd+5;while(*p==' ')p++;char*a=p;while(*a&&*a!=' ')a++;if(*a){*a++=0;while(*a==' ')a++;}else a=0;int pid=aurora_spawn(p,a);if(pid<0){aurora_puts("exec failed\n");return;}int status;while(!aurora_wait(pid,&status)){}return;}
 if(cmd[0])aurora_puts("unknown command\n");
}
int main(void){
 aurora_console_mode(1);aurora_puts("\nAurora Ring3 Shell ready.\naurora$ ");
 uint32_t n=0;
 while(running){char ch;if(aurora_console_read(&ch)<=0)continue;if(ch=='\n'){aurora_puts("\n");line[n]=0;run(line);n=0;if(running)aurora_puts("aurora$ ");}else if(ch=='\b'){if(n)n--;}else if(ch>=' '&&n+1<sizeof(line)){line[n++]=ch;char s[2]={ch,0};aurora_puts(s);}}
 aurora_console_mode(0);aurora_puts("Leaving Ring3 shell.\n");return 0;
}
