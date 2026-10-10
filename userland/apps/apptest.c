#include <aurora.h>
typedef struct{const char*path;const char*args;} test_case_t;
static const test_case_t cases[]={
 {"/bin/lifechk.elf",0},{"/bin/procchk.elf",0},{"/bin/copychk.elf",0},
 {"/bin/readchk.elf",0},{"/bin/readchk.elf",0},{"/bin/readchk.elf",0},
 {"/bin/cwdcheck.elf",0},{"/bin/cwdcheck.elf","paths"}
};
int main(void){
 if(aurora_chdir("/docs")<0)return 1;
 for(uint32_t i=0;i<sizeof(cases)/sizeof(cases[0]);i++){
  aurora_memory_info_t before,after;aurora_process_t processes[8];char cwd[128];
  if(aurora_memory_info(&before)<0)return 2;
  int count=aurora_process_list(processes,8);if(count<0)return 3;
  aurora_puts("Testing ");aurora_puts(cases[i].path);aurora_puts("\n");
  int pid=aurora_spawn(cases[i].path,cases[i].args),status=-1;
  if(pid<0||aurora_wait_until_exit((uint32_t)pid,&status)!=1||status)return (int)(10u+i);
  if(aurora_memory_info(&after)<0||after.managed_kib!=before.managed_kib||after.free_kib!=before.free_kib)return (int)(30u+i);
  if(aurora_process_list(processes,8)!=count||aurora_getcwd(cwd,sizeof(cwd))<0||!aurora_streq(cwd,"/docs"))return (int)(50u+i);
 }
 aurora_puts("Application suite: all eight cases passed.\n");
 aurora_syscall3(2,0x41555453u,0,0);return 0;
}
