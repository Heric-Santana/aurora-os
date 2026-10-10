#include <aurora.h>
static int child(const char*mode){
 if(aurora_chdir("/lcwd")<0)return 11;
 for(int i=0;i<4;i++)if(aurora_open("/llease.dat")!=i+3)return 12;
 if(aurora_streq(mode,"orphan")&&aurora_spawn("/bin/lifechk.elf","done")<0)return 16;
 if(aurora_streq(mode,"fault")){*(volatile uint32_t*)0x50000000u=1;return 13;}
 if(aurora_streq(mode,"hold")){
  if(aurora_write_file("/lready.dat","ready",5)<0)return 14;
  for(;;)aurora_yield();
 }
 return 23; /* All descriptors and cwd context intentionally left for exit cleanup. */
}
static int wait_ready(void){
 aurora_clock_t start,now;aurora_file_info_t info;
 if(aurora_clock(&start)<0||!start.frequency)return 0;
 do{if(aurora_stat("/lready.dat",&info)==0)return info.size==5;
  if(aurora_yield()<0||aurora_clock(&now)<0)return 0;
 }while((uint32_t)(now.ticks-start.ticks)<start.frequency*3u);
 return 0;
}
static int wait_recovery(const aurora_memory_info_t*baseline){
 aurora_clock_t start,now;aurora_memory_info_t memory;
 if(aurora_clock(&start)<0||!start.frequency)return 0;
 do{if(aurora_memory_info(&memory)<0)return 0;
  if(memory.managed_kib==baseline->managed_kib&&memory.free_kib==baseline->free_kib)return 1;
  if(aurora_yield()<0||aurora_clock(&now)<0)return 0;
 }while((uint32_t)(now.ticks-start.ticks)<start.frequency*3u);
 return 0;
}
int main(int argc,char**argv){
 if(argc>1)return child(argv[1]);
 char cwd[128],after[128];aurora_process_t processes[8];
 if(aurora_getcwd(cwd,sizeof(cwd))<0||aurora_mkdir("/lcwd")<0)return 1;
 for(uint32_t cycle=0;cycle<32;cycle++){
  if(aurora_write_file("/llease.dat","test",4)<0)return 2;
  aurora_memory_info_t baseline,memory;if(aurora_memory_info(&baseline)<0)return 3;
  int count=aurora_process_list(processes,8);if(count<0)return 4;
  uint32_t mode=cycle%4u;const char*args=mode==0?"done":mode==1?"fault":mode==2?"hold":"orphan";
  int pid=aurora_spawn("/bin/lifechk.elf",args);if(pid<0)return 5;
  if(mode==2){
   if(!wait_ready()||aurora_write_file("/llease.dat","bad",3)>=0||aurora_kill((uint32_t)pid)<0)return 6;
  }
  int status=-1,expected=mode==1?142:mode==2?143:23;
  if(aurora_wait_until_exit((uint32_t)pid,&status)!=1||status!=expected||aurora_wait((uint32_t)pid,&status)!=-1)return 7;
  if(mode==3&&!wait_recovery(&baseline))return 17;
  if(aurora_memory_info(&memory)<0||memory.managed_kib!=baseline.managed_kib||memory.free_kib!=baseline.free_kib)return 8;
  if(aurora_process_list(processes,8)!=count||aurora_getcwd(after,sizeof(after))<0||!aurora_streq(cwd,after))return 9;
  if(aurora_unlink("/llease.dat")<0||(mode==2&&aurora_unlink("/lready.dat")<0))return 10;
 }
 if(aurora_rmdir("/lcwd")<0)return 15;
 aurora_puts("Lifecycle stress: 32 cycles passed.\n");aurora_syscall3(2,0x41555233u,0,0);return 0;
}
