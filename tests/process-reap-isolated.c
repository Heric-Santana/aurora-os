#include "../kernel/scheduler.c"
static uint32_t destroyed;
void serial_write(const char*s){(void)s;}
void usermode_close_process_files(uint32_t pid){(void)pid;}
uint32_t paging_directory_address(void){return 0;}
void paging_destroy_address_space(uint32_t space){destroyed=space;}
void paging_switch_address_space(uint32_t space){(void)space;}
void tss_set_kernel_stack(uint32_t stack){(void)stack;}
void _start(void){
 int ok=1;
 scheduler_init();
 /* Isolate this fixture from process-control.c and exercise private-space
    teardown without leaving the scheduler's current task. */
 for(uint32_t i=1;i<MAX_TASKS;i++){
  tasks[i].state=TASK_UNUSED;
  pending_free[i]=parent_pid[i]=0;
  exits[i].valid=0;
 }
 current=0;tasks[0].pid=1;tasks[0].user=0;tasks[0].state=TASK_RUNNING;
 next_pid=100;
 uint32_t pid=scheduler_create_user_task_space(0x1000,0x2000,0x9000);
 ok=ok&&pid==100&&tasks[1].state==TASK_READY;
 ok=ok&&scheduler_terminate_status(pid,17);
 ok=ok&&tasks[1].state==TASK_TERMINATED&&pending_free[1]==0x9000;
 scheduler_reap_terminated();
 ok=ok&&destroyed==0x9000&&pending_free[1]==0;
 ok=ok&&tasks[1].state==TASK_UNUSED;
 uint32_t reused=scheduler_create_user_task_space(0x3000,0x4000,0xA000);
 ok=ok&&reused==101&&tasks[1].pid==101&&tasks[1].state==TASK_READY;
 ok=ok&&pending_free[1]==0&&parent_pid[1]==0&&!exits[1].valid;
 __asm__ volatile("int $0x80"::"a"(1),"b"(ok?0:1));for(;;){}
}
