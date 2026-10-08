#include <stdint.h>
#include <aurora/gdt.h>
#include <aurora/serial.h>
#include <aurora/usermode.h>
static uint8_t kernel_stack[4096] __attribute__((aligned(16)));
static uint8_t user_stack[4096] __attribute__((aligned(16)));
static volatile int passed;
extern void usermode_enter(void(*entry)(void),uint32_t user_esp);
extern void usermode_probe(void);
void usermode_syscall_probe(uint32_t magic,uint32_t cs){
 if(magic==0x41555233u&&(cs&3u)==3u){passed=1;serial_write("AURORA_RING3_OK\n");}
}
int usermode_self_test(void){
 passed=0;
 tss_set_kernel_stack((uint32_t)(kernel_stack+sizeof(kernel_stack)));
 usermode_enter(usermode_probe,(uint32_t)(user_stack+sizeof(user_stack)));
 return passed;
}
