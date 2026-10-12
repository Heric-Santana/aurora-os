#include <aurora.h>
int main(int argc,char**argv){
 if(argc>1&&aurora_streq(argv[1],"child")){for(;;)__asm__ volatile("pause");}
 if(argc>1&&aurora_streq(argv[1],"done"))return 23;
 uint32_t own=(uint32_t)aurora_getpid();
 if(aurora_kill(1)>=0||aurora_kill(own)>=0||aurora_kill(0xFFFFFFFFu)>=0)return 1;
 int child=aurora_spawn("/BIN/PROCCHK.ELF","child");if(child<0)return 2;
 aurora_process_t processes[8];int n=aurora_process_list(processes,8),found=0;
 for(int i=0;i<n;i++)if(processes[i].pid==(uint32_t)child&&processes[i].parent==own)found=1;
 if(!found||aurora_process_list(processes,9)>=0||aurora_process_list((aurora_process_t*)0x50000000u,8)>=0)return 3;
 int status=77;if(aurora_wait_timeout(child,&status,0)!=0||status!=77)return 4;
 aurora_clock_t before,after;
 if(aurora_clock(&before)<0||aurora_wait_timeout(child,&status,20)!=0||status!=77||aurora_clock(&after)<0||
    (uint32_t)(after.ticks-before.ticks)<(20u*before.frequency+999u)/1000u)return 7;
 if(aurora_wait_timeout(child,&status,60001u)!=-1||status!=77||aurora_wait_timeout(-1,&status,20)!=-1||status!=77)return 8;
 if(aurora_kill((uint32_t)child)<0)return 5;
 int r=aurora_wait_timeout(child,&status,1000u);
 if(r!=1||status!=143||aurora_wait(child,&status)>=0)return 6;
 child=aurora_spawn("/BIN/PROCCHK.ELF","done");status=-1;
 if(child<0||aurora_wait_timeout(child,&status,1000u)!=1||status!=23||aurora_wait_timeout(child,&status,0)!=-1)return 9;
 if(aurora_stop_children()!=0)return 10;
 child=aurora_spawn("/BIN/PROCCHK.ELF","child");
 if(child<0||aurora_stop_children()!=1||aurora_wait(child,&status)!=-1||aurora_stop_children()!=0)return 11;
 aurora_syscall3(2,0x41555233u,0,0);return 0;
}

