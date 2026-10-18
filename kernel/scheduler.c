#include <stdint.h>
#include <aurora/scheduler.h>
#include <aurora/serial.h>
#include <aurora/gdt.h>
#include <aurora/paging.h>
#include <aurora/usermode.h>
#define MAX_TASKS 12u
#define STACK_SIZE 4096u
typedef struct{uint32_t esp,pid,kstack_top,address_space;task_state_t state;uint8_t user;} task_t;
static task_t tasks[MAX_TASKS];
static uint8_t stacks[MAX_TASKS-1][STACK_SIZE] __attribute__((aligned(16)));
static uint32_t current,next_pid,switches;
static uint32_t pending_free[MAX_TASKS];
static uint32_t parent_pid[MAX_TASKS];
typedef struct{uint32_t pid;int status;uint8_t valid;} exit_record_t;
static exit_record_t exits[MAX_TASKS];
static volatile uint32_t worker_a,worker_b;
static void task_a(void){for(;;){worker_a++;__asm__ volatile("hlt");}}
static void task_b(void){for(;;){worker_b++;__asm__ volatile("hlt");}}
static void task_exit(void){scheduler_terminate(scheduler_current_pid());for(;;)__asm__ volatile("sti; hlt");}
static uint32_t make_stack(uint32_t slot,void(*entry)(void)){
 uint32_t*sp=(uint32_t*)(stacks[slot-1]+STACK_SIZE);
 *(--sp)=0x202u;*(--sp)=0x08u;*(--sp)=(uint32_t)entry;
 *(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;
 return(uint32_t)sp;
}
static uint32_t make_user_stack(uint32_t slot,uint32_t entry,uint32_t user_esp){
 uint32_t*sp=(uint32_t*)(stacks[slot-1]+STACK_SIZE);
 *(--sp)=0x23u;*(--sp)=user_esp;*(--sp)=0x202u;*(--sp)=0x1Bu;*(--sp)=entry;
 *(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;
 return(uint32_t)sp;
}
static int slot_for_pid(uint32_t pid){for(uint32_t i=0;i<MAX_TASKS;i++)if(tasks[i].state!=TASK_UNUSED&&tasks[i].pid==pid)return(int)i;return-1;}
/* Never issue PID zero or reuse a PID that is still present in a task slot.
   Handles 32-bit wraparound without changing the process ABI. */
static uint32_t allocate_pid(void){
 for(uint32_t tries=0;tries<MAX_TASKS+1u;tries++){
  uint32_t candidate=next_pid++;
  if(next_pid<2u)next_pid=2u;
  if(candidate>=2u&&slot_for_pid(candidate)<0)return candidate;
 }
 return 0;
}
static uint32_t runnable_count(void){uint32_t n=0;for(uint32_t i=0;i<MAX_TASKS;i++)if(tasks[i].state==TASK_READY||tasks[i].state==TASK_RUNNING)n++;return n;}
uint32_t scheduler_create_kernel_task(void(*entry)(void)){
 if(!entry)return 0;
 for(uint32_t i=1;i<MAX_TASKS;i++)if(tasks[i].state==TASK_UNUSED){
  uint32_t pid=allocate_pid();if(!pid)return 0;
  parent_pid[i]=0;pending_free[i]=0;exits[i].valid=0;
  tasks[i].esp=make_stack(i,entry);tasks[i].pid=pid;tasks[i].kstack_top=(uint32_t)(stacks[i-1]+STACK_SIZE);tasks[i].address_space=paging_directory_address();tasks[i].user=0;tasks[i].state=TASK_READY;return tasks[i].pid;
 }
 return 0;
}
uint32_t scheduler_create_user_task(uint32_t entry,uint32_t user_esp){return scheduler_create_user_task_space(entry,user_esp,paging_directory_address());}
int scheduler_user_slot_available(void){for(uint32_t i=1;i<MAX_TASKS;i++)if(tasks[i].state==TASK_UNUSED)return 1;return 0;}
uint32_t scheduler_create_user_task_space(uint32_t entry,uint32_t user_esp,uint32_t address_space){
 if(!entry||!user_esp||!address_space)return 0;
 for(uint32_t i=1;i<MAX_TASKS;i++)if(tasks[i].state==TASK_UNUSED){
  uint32_t pid=allocate_pid();if(!pid)return 0;
  parent_pid[i]=0;pending_free[i]=0;exits[i].valid=0;
  tasks[i].esp=make_user_stack(i,entry,user_esp);tasks[i].pid=pid;
  tasks[i].kstack_top=(uint32_t)(stacks[i-1]+STACK_SIZE);tasks[i].address_space=address_space;tasks[i].user=1;parent_pid[i]=0;exits[i].valid=0;tasks[i].state=TASK_READY;
  serial_write("AURORA_USER_PROCESS_READY\n");return tasks[i].pid;
 }
 return 0;
}
void scheduler_init(void){
 for(uint32_t i=0;i<MAX_TASKS;i++){pending_free[i]=0;parent_pid[i]=0;tasks[i].esp=0;tasks[i].pid=0;tasks[i].kstack_top=0;tasks[i].address_space=paging_directory_address();tasks[i].user=0;tasks[i].state=TASK_UNUSED;}
 for(uint32_t i=0;i<MAX_TASKS;i++){exits[i].pid=0;exits[i].status=0;exits[i].valid=0;}current=0;next_pid=2;switches=worker_a=worker_b=0;tasks[0].pid=1;tasks[0].state=TASK_RUNNING;
 scheduler_create_kernel_task(task_a);scheduler_create_kernel_task(task_b);
 serial_write("AURORA_SCHED_READY\n");
}
uint32_t scheduler_tick(uint32_t esp){
 tasks[current].esp=esp;
 if(tasks[current].state==TASK_RUNNING)tasks[current].state=TASK_READY;
 if(!runnable_count())return esp;
 /* With no other ready task, preserve the running context and avoid
    needless CR3/TSS updates and inflated context-switch statistics. */
 if(tasks[current].state==TASK_READY&&runnable_count()==1u){
  tasks[current].state=TASK_RUNNING;
  return esp;
 }
 uint32_t next=current;
 for(uint32_t n=0;n<MAX_TASKS;n++){next=(next+1u)%MAX_TASKS;if(tasks[next].state==TASK_READY)break;}
 if(tasks[next].state!=TASK_READY)return esp;
 current=next;tasks[current].state=TASK_RUNNING;if(tasks[current].user)tss_set_kernel_stack(tasks[current].kstack_top);paging_switch_address_space(tasks[current].address_space?tasks[current].address_space:paging_directory_address());scheduler_reap_terminated();switches++;
 if(switches==1)serial_write("AURORA_SCHED_SWITCH\n");
 return tasks[current].esp;
}
uint32_t scheduler_switches(void){return switches;}
uint32_t scheduler_current_pid(void){return tasks[current].pid;}
int scheduler_current_is_user(void){return tasks[current].user!=0;}
uint32_t scheduler_task_count(void){uint32_t n=0;for(uint32_t i=0;i<MAX_TASKS;i++)if(tasks[i].state!=TASK_UNUSED&&tasks[i].state!=TASK_TERMINATED)n++;return n;}
task_state_t scheduler_task_state(uint32_t pid){int s=slot_for_pid(pid);return s<0?TASK_UNUSED:tasks[s].state;}
int scheduler_block(uint32_t pid){int s=slot_for_pid(pid);if(s<0||pid==1||(tasks[s].state!=TASK_READY&&tasks[s].state!=TASK_RUNNING))return 0;tasks[s].state=TASK_BLOCKED;return 1;}
int scheduler_wake(uint32_t pid){int s=slot_for_pid(pid);if(s<0||tasks[s].state!=TASK_BLOCKED)return 0;tasks[s].state=TASK_READY;return 1;}
int scheduler_terminate_status(uint32_t pid,int status){int s=slot_for_pid(pid);if(s<0||pid==1||tasks[s].state==TASK_TERMINATED)return 0;if(tasks[s].user)usermode_close_process_files(pid);for(uint32_t i=1;i<MAX_TASKS;i++)if(parent_pid[i]==pid){parent_pid[i]=0;exits[i].valid=0;if(tasks[i].state==TASK_TERMINATED&&!pending_free[i])tasks[i].state=TASK_UNUSED;}exits[s].pid=pid;exits[s].status=status;exits[s].valid=1;tasks[s].state=TASK_TERMINATED;if(tasks[s].user&&tasks[s].address_space!=paging_directory_address())pending_free[s]=tasks[s].address_space;return 1;}
int scheduler_terminate(uint32_t pid){return scheduler_terminate_status(pid,0);}
int scheduler_wait_status(uint32_t pid,int*status){if(pid<2u||pid==tasks[current].pid)return -1;uint32_t caller=tasks[current].pid;scheduler_reap_terminated();for(uint32_t i=1;i<MAX_TASKS;i++)if(exits[i].valid&&exits[i].pid==pid&&parent_pid[i]==caller){if(status)*status=exits[i].status;exits[i].valid=0;parent_pid[i]=0;if(tasks[i].state==TASK_TERMINATED&&!pending_free[i])tasks[i].state=TASK_UNUSED;return 1;}int slot=slot_for_pid(pid);if(slot<0||parent_pid[slot]!=caller)return -1;return 0;}
void scheduler_reap_terminated(void){
 for(uint32_t i=1;i<MAX_TASKS;i++){
  if(i==current||tasks[i].state!=TASK_TERMINATED)continue;
  if(pending_free[i]){
   uint32_t space=pending_free[i];pending_free[i]=0;
   paging_destroy_address_space(space);
   tasks[i].address_space=paging_directory_address();
   tasks[i].user=0;
   serial_write("AURORA_PROCESS_REAP_OK\n");
  }
  /* A dead task without a live user parent has no waiter. Release its
     scheduler slot even when it owned no private address space. */
  int parent=slot_for_pid(parent_pid[i]);
  int keep=exits[i].valid&&parent>=0&&tasks[parent].user&&tasks[parent].state!=TASK_TERMINATED;
  if(!keep){tasks[i].state=TASK_UNUSED;exits[i].valid=0;parent_pid[i]=0;}
 }
}
int scheduler_self_test(void){
 uint32_t s=switches;
 for(uint32_t i=0;i<16u&&switches==s;i++)__asm__ volatile("sti; hlt":::"memory");
 if(switches>s&&scheduler_task_count()>=3){
  serial_write("AURORA_SCHED_PREEMPT_OK\n");
  return 1;
 }
 serial_write("AURORA_SCHED_PREEMPT_FAIL\n");
 return 0;
}

int scheduler_adopt_user_child(uint32_t pid){
 int s=slot_for_pid(pid);
 if(s<0||!tasks[current].user||parent_pid[s]||s==(int)current||
    !tasks[s].user||tasks[s].state==TASK_TERMINATED)return 0;
 /* Reject cycles: a task cannot adopt one of its own ancestors. */
 uint32_t ancestor=tasks[current].pid;
 for(uint32_t depth=0;ancestor&&depth<MAX_TASKS;depth++){
  if(ancestor==pid)return 0;
  int parent_slot=slot_for_pid(ancestor);
  /* An ancestry chain pointing to a missing task is invalid. */
  if(parent_slot<0)return 0;
  ancestor=parent_pid[parent_slot];
 }
 if(ancestor)return 0; /* Corrupt or cyclic ancestry: fail closed. */
 parent_pid[s]=tasks[current].pid;return 1;
}

uint32_t scheduler_process_snapshot(aurora_process_t*out,uint32_t capacity){
 if(!out||!capacity)return 0;uint32_t n=0;
 for(uint32_t i=0;i<MAX_TASKS&&n<capacity;i++)if(tasks[i].state!=TASK_UNUSED){
  out[n].pid=tasks[i].pid;out[n].parent=parent_pid[i];out[n].state=(uint32_t)tasks[i].state;n++;
 }
 return n;
}
int scheduler_kill_user_child(uint32_t pid){
 int s=slot_for_pid(pid);
 if(!tasks[current].user||s<0||pid<2u||pid==tasks[current].pid||!tasks[s].user||
    parent_pid[s]!=tasks[current].pid||tasks[s].state==TASK_TERMINATED)return 0;
 return scheduler_terminate_status(pid,143);
}

