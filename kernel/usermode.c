#include <stdint.h>
#include <aurora/gdt.h>
#include <aurora/paging.h>
#include <aurora/pmm.h>
#include <aurora/serial.h>
#include <aurora/usermode.h>
#define USER_CODE_VIRT  0x40000000u
#define USER_STACK_VIRT 0x40001000u
#define USER_STACK_TOP  0x40002000u
static uint8_t kernel_stack[4096] __attribute__((aligned(16)));
static volatile int passed;
extern void usermode_enter(void(*entry)(void),uint32_t user_esp);
void usermode_syscall_probe(uint32_t magic,uint32_t cs){
 if(magic==0x41555233u&&(cs&3u)==3u){passed=1;serial_write("AURORA_RING3_OK\n");}
}
int usermode_self_test(void){
 static const uint8_t probe[]={0xB8,0x33,0x52,0x55,0x41,0xCD,0x80,0xEB,0xFE};
 uint32_t code_phys=pmm_alloc_page(),stack_phys=pmm_alloc_page();
 if(!code_phys||!stack_phys){if(code_phys)pmm_free_page(code_phys);if(stack_phys)pmm_free_page(stack_phys);serial_write("AURORA_RING3_MAP_FAIL\n");return 0;}
 if(!paging_map_page(USER_CODE_VIRT,code_phys,PAGING_USER|PAGING_WRITE)){pmm_free_page(code_phys);pmm_free_page(stack_phys);serial_write("AURORA_RING3_MAP_FAIL\n");return 0;}
 if(!paging_map_page(USER_STACK_VIRT,stack_phys,PAGING_USER|PAGING_WRITE)){paging_unmap_page(USER_CODE_VIRT);pmm_free_page(code_phys);pmm_free_page(stack_phys);serial_write("AURORA_RING3_MAP_FAIL\n");return 0;}
 for(uint32_t i=0;i<sizeof(probe);i++)((volatile uint8_t*)USER_CODE_VIRT)[i]=probe[i];
 for(uint32_t i=sizeof(probe);i<4096u;i++)((volatile uint8_t*)USER_CODE_VIRT)[i]=0x90;
 passed=0;
 tss_set_kernel_stack((uint32_t)(kernel_stack+sizeof(kernel_stack)));
 serial_write("AURORA_RING3_ISOLATED_MAP_OK\n");
 usermode_enter((void(*)(void))USER_CODE_VIRT,USER_STACK_TOP);
 return passed;
}
