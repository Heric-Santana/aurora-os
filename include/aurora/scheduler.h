#ifndef AURORA_SCHEDULER_H
#define AURORA_SCHEDULER_H
#include <stdint.h>
typedef enum{TASK_UNUSED=0,TASK_READY,TASK_RUNNING,TASK_BLOCKED,TASK_TERMINATED} task_state_t;
typedef struct{uint32_t pid,parent,state;} aurora_process_t;
uint32_t scheduler_process_snapshot(aurora_process_t*out,uint32_t capacity);
int scheduler_kill_user_child(uint32_t pid);
void scheduler_init(void);
uint32_t scheduler_tick(uint32_t esp);
uint32_t scheduler_switches(void);
uint32_t scheduler_task_count(void);
uint32_t scheduler_current_pid(void);
int scheduler_user_slot_available(void);
int scheduler_current_is_user(void);
uint32_t scheduler_create_kernel_task(void(*entry)(void));
uint32_t scheduler_create_user_task(uint32_t entry,uint32_t user_esp);
uint32_t scheduler_create_user_task_space(uint32_t entry,uint32_t user_esp,uint32_t address_space);
int scheduler_block(uint32_t pid);
int scheduler_wake(uint32_t pid);
int scheduler_terminate(uint32_t pid);
int scheduler_terminate_status(uint32_t pid,int status);
int scheduler_adopt_user_child(uint32_t pid);
int scheduler_wait_status(uint32_t pid,int *status);
void scheduler_reap_terminated(void);
task_state_t scheduler_task_state(uint32_t pid);
int scheduler_self_test(void);
#endif

