#include "../kernel/scheduler.c"
static uint32_t freed;
void serial_write(const char*s){(void)s;}
void usermode_close_process_files(uint32_t pid){(void)pid;}
uint32_t paging_directory_address(void){return 0;}
void paging_destroy_address_space(uint32_t space){freed=space;}
void paging_switch_address_space(uint32_t space){(void)space;}
void tss_set_kernel_stack(uint32_t stack){(void)stack;}
void _start(void){
 current=0;tasks[0].pid=100;tasks[0].user=1;tasks[0].state=TASK_RUNNING;
 tasks[1].pid=200;tasks[1].user=1;tasks[1].state=TASK_READY;tasks[1].address_space=0x4000;parent_pid[1]=100;
 tasks[2].pid=300;tasks[2].user=1;tasks[2].state=TASK_READY;parent_pid[2]=999;
 aurora_process_t snapshot[MAX_TASKS];int ok=scheduler_process_snapshot(snapshot,MAX_TASKS)==3;
 aurora_process_t guard[2];
 guard[0].pid=0xAABBCCDDu;guard[1].pid=0x11223344u;
 ok=ok&&scheduler_process_snapshot(guard,0)==0;
 ok=ok&&guard[0].pid==0xAABBCCDDu&&guard[1].pid==0x11223344u;
 ok=ok&&scheduler_process_snapshot((aurora_process_t*)0,2)==0;
 ok=ok&&scheduler_process_snapshot(guard,1)==1;
 ok=ok&&guard[0].pid==100&&guard[1].pid==0x11223344u;
 ok=ok&&snapshot[1].pid==200&&snapshot[1].parent==100;
 int invalid_status=0x12345678;
 ok=ok&&scheduler_wait_status(0,&invalid_status)==-1;
 ok=ok&&scheduler_wait_status(1,&invalid_status)==-1;
 ok=ok&&scheduler_wait_status(100,&invalid_status)==-1;
 ok=ok&&invalid_status==0x12345678;
 ok=ok&&!scheduler_kill_user_child(0)&&!scheduler_kill_user_child(100)&&!scheduler_kill_user_child(300)&&!scheduler_kill_user_child(1);
 ok=ok&&scheduler_kill_user_child(200)&&tasks[1].state==TASK_TERMINATED;
 scheduler_reap_terminated();
 ok=ok&&freed==0x4000&&tasks[1].state==TASK_TERMINATED;
 current=2;int status=0;ok=ok&&scheduler_wait_status(200,&status)==-1;
 current=0;ok=ok&&scheduler_wait_status(200,&status)==1&&status==143&&tasks[1].state==TASK_UNUSED;
 ok=ok&&scheduler_wait_status(200,&status)==-1;
 tasks[1].pid=400;tasks[1].user=1;tasks[1].state=TASK_READY;tasks[1].address_space=0x5000;parent_pid[1]=100;
 ok=ok&&scheduler_terminate_status(400,23)&&!scheduler_terminate_status(400,99);
 freed=0;ok=ok&&scheduler_wait_status(400,&status)==1&&status==23&&freed==0x5000&&tasks[1].state==TASK_UNUSED;
 ok=ok&&scheduler_wait_status(400,&status)==-1;
 for(uint32_t i=1;i<MAX_TASKS;i++)tasks[i].state=TASK_READY;
 ok=ok&&!scheduler_user_slot_available();tasks[3].state=TASK_TERMINATED;
 ok=ok&&!scheduler_user_slot_available();tasks[3].state=TASK_UNUSED;
 ok=ok&&scheduler_user_slot_available();
 for(uint32_t i=1;i<MAX_TASKS;i++){tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;exits[i].valid=0;}
 tasks[1].pid=600;tasks[1].user=1;tasks[1].state=TASK_READY;tasks[1].address_space=0x6000;parent_pid[1]=100;
 tasks[2].pid=700;tasks[2].user=1;tasks[2].state=TASK_READY;tasks[2].address_space=0x7000;parent_pid[2]=600;
 ok=ok&&scheduler_terminate_status(600,23)&&parent_pid[2]==0&&tasks[2].state==TASK_READY;
 ok=ok&&scheduler_wait_status(600,&status)==1&&status==23&&freed==0x6000;
 ok=ok&&scheduler_terminate_status(700,7);scheduler_reap_terminated();
 ok=ok&&freed==0x7000&&tasks[2].state==TASK_UNUSED&&scheduler_wait_status(700,&status)==-1;
 /* Kernel tasks and user tasks using the shared address space must
    release slots without waiting for a private page directory. */
 for(uint32_t i=1;i<MAX_TASKS;i++){tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;exits[i].valid=0;}
 tasks[1].pid=800;tasks[1].user=0;tasks[1].state=TASK_READY;
 ok=ok&&scheduler_terminate_status(800,0);
 scheduler_reap_terminated();
 ok=ok&&tasks[1].state==TASK_UNUSED&&scheduler_user_slot_available();
 tasks[1].pid=801;tasks[1].user=1;tasks[1].state=TASK_READY;
 tasks[1].address_space=paging_directory_address();
 ok=ok&&scheduler_terminate_status(801,0);
 scheduler_reap_terminated();
 ok=ok&&tasks[1].state==TASK_UNUSED;
 /* Child adoption requires a live, distinct user task without a parent. */
 for(uint32_t i=1;i<MAX_TASKS;i++){tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;exits[i].valid=0;}
 current=0;tasks[0].pid=100;tasks[0].user=1;tasks[0].state=TASK_RUNNING;
 tasks[1].pid=810;tasks[1].user=0;tasks[1].state=TASK_READY;
 ok=ok&&!scheduler_adopt_user_child(100)&&!scheduler_adopt_user_child(810);
 tasks[1].user=1;tasks[1].state=TASK_TERMINATED;
 ok=ok&&!scheduler_adopt_user_child(810);
 tasks[1].state=TASK_READY;
 ok=ok&&scheduler_adopt_user_child(810)&&parent_pid[1]==100;
 ok=ok&&!scheduler_adopt_user_child(810);
 parent_pid[1]=0;
 /* Reject adoption cycles across multiple user processes. */
 tasks[2].pid=811;tasks[2].user=1;tasks[2].state=TASK_READY;
 parent_pid[0]=810;parent_pid[1]=811;parent_pid[2]=0;
 ok=ok&&!scheduler_adopt_user_child(811);
 ok=ok&&parent_pid[2]==0;
 parent_pid[0]=0;parent_pid[1]=0;
 ok=ok&&scheduler_adopt_user_child(811)&&parent_pid[2]==100;
 parent_pid[2]=0;
 /* A dangling parent in the caller's ancestry must fail closed. */
 parent_pid[0]=9999;
 ok=ok&&!scheduler_adopt_user_child(811)&&parent_pid[2]==0;
 parent_pid[0]=0;
 ok=ok&&scheduler_adopt_user_child(811)&&parent_pid[2]==100;
 parent_pid[2]=0;
 /* Block/wake state transitions must be idempotence-safe and never
    revive a terminated task or block the protected kernel task. */
 for(uint32_t i=1;i<MAX_TASKS;i++){tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;exits[i].valid=0;}
 tasks[1].pid=900;tasks[1].user=0;tasks[1].state=TASK_READY;
 ok=ok&&!scheduler_block(1)&&!scheduler_block(9999);
 ok=ok&&scheduler_block(900)&&tasks[1].state==TASK_BLOCKED;
 ok=ok&&!scheduler_block(900)&&scheduler_wake(900);
 ok=ok&&tasks[1].state==TASK_READY&&!scheduler_wake(900);
 ok=ok&&scheduler_terminate_status(900,0);
 ok=ok&&!scheduler_block(900)&&!scheduler_wake(900);
 scheduler_reap_terminated();
 ok=ok&&tasks[1].state==TASK_UNUSED;
 /* A single runnable task should keep its context without a switch. */
 for(uint32_t i=1;i<MAX_TASKS;i++){tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;exits[i].valid=0;}
 current=0;tasks[0].state=TASK_RUNNING;
 uint32_t solo_switches=switches;
 ok=ok&&scheduler_tick(0xABCDu)==0xABCDu;
 ok=ok&&tasks[0].state==TASK_RUNNING&&switches==solo_switches;
 /* A ready peer must still receive the next time slice. */
 tasks[1].pid=901;tasks[1].state=TASK_READY;tasks[1].address_space=0;
 ok=ok&&scheduler_tick(0x1234u)==tasks[1].esp;
 ok=ok&&current==1&&tasks[1].state==TASK_RUNNING&&switches==solo_switches+1u;
 current=0;tasks[0].state=TASK_RUNNING;tasks[1].state=TASK_UNUSED;
 /* A temporarily empty run queue must never resurrect a blocked
    or terminated task as RUNNING. */
 for(uint32_t i=1;i<MAX_TASKS;i++){tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;exits[i].valid=0;}
 current=0;tasks[0].state=TASK_BLOCKED;
 uint32_t saved_switches=switches;
 ok=ok&&scheduler_tick(0x1234u)==0x1234u;
 ok=ok&&tasks[0].state==TASK_BLOCKED&&switches==saved_switches;
 tasks[0].state=TASK_TERMINATED;
 ok=ok&&scheduler_tick(0x5678u)==0x5678u;
 ok=ok&&tasks[0].state==TASK_TERMINATED&&switches==saved_switches;
 tasks[0].state=TASK_RUNNING;
 /* Reusing a task slot must not inherit stale parent/exit bookkeeping. */
 for(uint32_t i=1;i<MAX_TASKS;i++){tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;exits[i].valid=0;}
 parent_pid[1]=1234;pending_free[1]=0x9000;exits[1].valid=1;
 next_pid=1000;
 uint32_t new_pid=scheduler_create_kernel_task(task_a);
 ok=ok&&new_pid==1000&&tasks[1].state==TASK_READY;
 ok=ok&&parent_pid[1]==0&&pending_free[1]==0&&!exits[1].valid;
 tasks[1].state=TASK_UNUSED;
 parent_pid[1]=1234;pending_free[1]=0x9000;exits[1].valid=1;
 new_pid=scheduler_create_user_task_space(0x1000,0x2000,0x3000);
 ok=ok&&new_pid==1001&&tasks[1].state==TASK_READY&&tasks[1].user;
 ok=ok&&parent_pid[1]==0&&pending_free[1]==0&&!exits[1].valid;
 tasks[1].state=TASK_UNUSED;
 /* PID rollover must skip 0/1 and active IDs. */
 for(uint32_t i=1;i<MAX_TASKS;i++){tasks[i].state=TASK_UNUSED;pending_free[i]=parent_pid[i]=0;exits[i].valid=0;}
 next_pid=0xFFFFFFFFu;
 ok=ok&&allocate_pid()==0xFFFFFFFFu;
 ok=ok&&allocate_pid()==2u;
 tasks[1].pid=3u;tasks[1].state=TASK_READY;
 next_pid=3u;
 ok=ok&&allocate_pid()==4u;
 tasks[1].state=TASK_UNUSED;
 next_pid=0u;
 ok=ok&&allocate_pid()==2u;
 __asm__ volatile("int $0x80"::"a"(1),"b"(ok?0:1));for(;;){}
}

