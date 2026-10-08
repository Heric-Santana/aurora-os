#ifndef AURORA_USERMODE_H
#define AURORA_USERMODE_H
#include <stdint.h>
int usermode_self_test(void);
void usermode_close_process_files(uint32_t pid);
uint32_t usermode_syscall_dispatch(uint32_t number,uint32_t arg,uint32_t arg2,uint32_t arg3,uint32_t cs);
#endif
