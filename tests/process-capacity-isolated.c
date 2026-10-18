#include "../kernel/scheduler.c"
static uint32_t destroyed_count;
void serial_write(const char*s){(void)s;}
void usermode_close_process_files(uint32_t pid){(void)pid;}
uint32_t paging_directory_address(void){return 0;}
void paging_destroy_address_space(uint32_t space){(void)space;destroyed_count++;}
void paging_switch_address_space(uint32_t space){(void)space;}
void tss_set_kernel_stack(uint32_t stack){(void)stack;}
void _start(void){
 int ok=1;
 scheduler_init();
 /* Begin from a clean, isolated scheduler fixture. */
 for(uint32_t i=1;i<MAX_TASKS;i++){
  tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;
  exits[i].valid=0;
 }
 current=0;tasks[0].state=TASK_RUNNING;next_pid=1000;
 uint32_t pids[MAX_TASKS];
 for(uint32_t i=1;i<MAX_TASKS;i++){
  pids[i]=scheduler_create_user_task_space(0x1000,0x2000,0x8000+i*0x1000);
  ok=ok&&pids[i]!=0&&scheduler_task_state(pids[i])==TASK_READY;
 }
 ok=ok&&!scheduler_user_slot_available();
 ok=ok&&scheduler_create_user_task_space(0x1000,0x2000,0xF000)==0;
 ok=ok&&scheduler_create_kernel_task(task_a)==0;
 for(uint32_t i=1;i<MAX_TASKS;i+=2){
  ok=ok&&scheduler_terminate_status(pids[i],0);
 }
 scheduler_reap_terminated();
 ok=ok&&destroyed_count==MAX_TASKS/2;
 for(uint32_t i=1;i<MAX_TASKS;i+=2){
  ok=ok&&scheduler_task_state(pids[i])==TASK_UNUSED;
 }
 for(uint32_t i=1;i<MAX_TASKS;i+=2){
  uint32_t replacement=scheduler_create_user_task_space(0x3000,0x4000,0x10000+i*0x1000);
  ok=ok&&replacement!=0&&replacement!=pids[i];
 }
 ok=ok&&!scheduler_user_slot_available();
 /* Validate that every active PID is unique after the reuse cycle. */
 for(uint32_t i=1;i<MAX_TASKS;i++){
  if(tasks[i].state==TASK_UNUSED)continue;
  ok=ok&&tasks[i].pid>=2u;
  for(uint32_t j=i+1;j<MAX_TASKS;j++){
   if(tasks[j].state!=TASK_UNUSED)ok=ok&&tasks[i].pid!=tasks[j].pid;
  }
 }
 ok=ok&&scheduler_task_count()==MAX_TASKS;
 __asm__ volatile("int $0x80"::"a"(1),"b"(ok?0:1));for(;;){}
}
