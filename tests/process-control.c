#include "../kernel/scheduler.c"
static uint32_t freed;
void serial_write(const char*s){(void)s;}
void usermode_close_process_files(uint32_t pid){(void)pid;}
uint32_t paging_directory_address(void){return 0;}
void paging_destroy_address_space(uint32_t space){freed=space;}
void _start(void){
 current=0;tasks[0].pid=100;tasks[0].user=1;tasks[0].state=TASK_RUNNING;
 tasks[1].pid=200;tasks[1].user=1;tasks[1].state=TASK_READY;tasks[1].address_space=0x4000;parent_pid[1]=100;
 tasks[2].pid=300;tasks[2].user=1;tasks[2].state=TASK_READY;parent_pid[2]=999;
 tasks[3].pid=1;tasks[3].user=0;tasks[3].state=TASK_READY;
 aurora_process_t snapshot[8];snapshot[2].pid=0x12345678;int ok=scheduler_process_snapshot(snapshot,2)==2&&snapshot[2].pid==0x12345678;
 ok=ok&&scheduler_process_snapshot(snapshot,8)==4;
 ok=ok&&snapshot[1].pid==200&&snapshot[1].parent==100;
 ok=ok&&!scheduler_kill_user_child(100)&&!scheduler_kill_user_child(300)&&!scheduler_kill_user_child(1);
 ok=ok&&scheduler_kill_user_child(200)&&tasks[1].state==TASK_TERMINATED;
 scheduler_reap_terminated();
 ok=ok&&freed==0x4000&&tasks[1].state==TASK_TERMINATED;
 current=2;int status=0;ok=ok&&scheduler_wait_status(200,&status)==-1;
 current=0;ok=ok&&scheduler_wait_status(200,&status)==1&&status==143&&tasks[1].state==TASK_UNUSED;
 ok=ok&&scheduler_wait_status(200,&status)==-1;
 __asm__ volatile("int $0x80"::"a"(1),"b"(ok?0:1));for(;;){}
}
