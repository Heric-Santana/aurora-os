#include <stdint.h>
#include <aurora/scheduler.h>
#include <aurora/serial.h>
#define MAX_TASKS 3u
#define STACK_SIZE 4096u
typedef struct{uint32_t esp;uint32_t active;} task_t;
static task_t tasks[MAX_TASKS];static uint8_t stacks[MAX_TASKS-1][STACK_SIZE] __attribute__((aligned(16)));
static uint32_t current,count,switches;static volatile uint32_t worker_a,worker_b;
static void task_a(void){for(;;){worker_a++;__asm__ volatile("hlt");}}
static void task_b(void){for(;;){worker_b++;__asm__ volatile("hlt");}}
static uint32_t make_stack(uint32_t n,void(*entry)(void)){uint32_t*sp=(uint32_t*)(stacks[n-1]+STACK_SIZE);*(--sp)=0x202u;*(--sp)=0x08u;*(--sp)=(uint32_t)entry;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;*(--sp)=0;return(uint32_t)sp;}
void scheduler_init(void){current=0;count=3;switches=worker_a=worker_b=0;tasks[0].esp=0;tasks[0].active=1;tasks[1].esp=make_stack(1,task_a);tasks[1].active=1;tasks[2].esp=make_stack(2,task_b);tasks[2].active=1;serial_write("AURORA_SCHED_READY\n");}
uint32_t scheduler_tick(uint32_t esp){if(count<2)return esp;tasks[current].esp=esp;uint32_t next=(current+1u)%count;if(!tasks[next].active)return esp;current=next;switches++;if(switches==1)serial_write("AURORA_SCHED_SWITCH\n");return tasks[current].esp;}
uint32_t scheduler_switches(void){return switches;}
int scheduler_self_test(void){uint32_t s=switches,a=worker_a,b=worker_b;for(uint32_t i=0;i<12u&&(switches==s||worker_a==a||worker_b==b);i++)__asm__ volatile("sti; hlt":::"memory");if(switches>s&&worker_a>a&&worker_b>b){serial_write("AURORA_SCHED_PREEMPT_OK\n");return 1;}return 0;}
