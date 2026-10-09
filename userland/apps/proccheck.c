#include <aurora.h>
int main(int argc,char**argv){
 if(argc>1&&aurora_streq(argv[1],"child")){for(;;)__asm__ volatile("pause");}
 uint32_t own=(uint32_t)aurora_getpid();
 if(aurora_kill(1)>=0||aurora_kill(own)>=0||aurora_kill(0xFFFFFFFFu)>=0)return 1;
 int child=aurora_spawn("/BIN/PROCCHECK.ELF","child");if(child<0)return 2;
 aurora_process_t processes[8];int n=aurora_process_list(processes,8),found=0;
 for(int i=0;i<n;i++)if(processes[i].pid==(uint32_t)child&&processes[i].parent==own)found=1;
 if(!found||aurora_process_list(processes,9)>=0||aurora_process_list((aurora_process_t*)0x50000000u,8)>=0)return 3;
 int status=0;if(aurora_wait(child,&status)!=0)return 4;
 if(aurora_kill((uint32_t)child)<0)return 5;
 int r;do{r=aurora_wait(child,&status);}while(r==0);
 if(r!=1||status!=143||aurora_wait(child,&status)>=0)return 6;
 aurora_syscall3(2,0x41555233u,0,0);return 0;
}
