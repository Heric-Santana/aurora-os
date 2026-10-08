#include <stdint.h>
#include <aurora/paging.h>
#include <aurora/pmm.h>
#include <aurora/serial.h>
#include <aurora/usermode.h>
#include <aurora/scheduler.h>
#include <aurora/terminal.h>
#define USER_CODE_VIRT  0x40000000u
#define USER_STACK_VIRT 0x40001000u
#define USER_STACK_TOP  0x40002000u
static volatile int passed;
static int copy_from_user_byte(uint32_t address,uint8_t*out){
 if(!out||address<0x40000000u||address>=0xC0000000u)return 0;
 uint32_t phys=paging_get_physical_in(paging_current_address_space(),address);
 if(!phys)return 0;
 *out=*(volatile uint8_t*)phys;
 return 1;
}
void usermode_syscall_dispatch(uint32_t number,uint32_t arg,uint32_t cs){
 if((cs&3u)!=3u||!scheduler_current_is_user())return;
 if(number==0u){serial_write("AURORA_SYSCALL_EXIT_OK\n");scheduler_terminate(scheduler_current_pid());return;}
 if(number==1u){uint32_t n=0;uint8_t ch;if(arg<0x40000000u||arg>=0xC0000000u){serial_write("AURORA_SYSCALL_BAD_USER_PTR_OK\n");return;}while(n<256u){if(!copy_from_user_byte(arg+n,&ch)){serial_write("AURORA_SYSCALL_BAD_USER_PTR_OK\n");return;}if(!ch)break;terminal_putc((char)ch);n++;}serial_write("AURORA_SYSCALL_WRITE_OK\n");return;}
 if(number==2u){if(arg==0x41555233u){passed=1;serial_write("AURORA_RING3_OK\n");serial_write("AURORA_USER_PROCESS_SYSCALL_OK\n");}serial_write("AURORA_SYSCALL_GETPID_OK\n");}
}
int usermode_self_test(void){
 static const uint8_t probe[]={0xB8,0x02,0x00,0x00,0x00,0xBB,0x33,0x52,0x55,0x41,0xCD,0x80,0xB8,0x01,0x00,0x00,0x00,0x31,0xDB,0xCD,0x80,0xEB,0xFE};
 uint32_t code_phys=pmm_alloc_page(),stack_phys=pmm_alloc_page();
 if(!code_phys||!stack_phys){if(code_phys)pmm_free_page(code_phys);if(stack_phys)pmm_free_page(stack_phys);serial_write("AURORA_RING3_MAP_FAIL\n");return 0;}
 if(!paging_map_page(USER_CODE_VIRT,code_phys,PAGING_USER|PAGING_WRITE)){pmm_free_page(code_phys);pmm_free_page(stack_phys);serial_write("AURORA_RING3_MAP_FAIL\n");return 0;}
 if(!paging_map_page(USER_STACK_VIRT,stack_phys,PAGING_USER|PAGING_WRITE)){paging_unmap_page(USER_CODE_VIRT);pmm_free_page(code_phys);pmm_free_page(stack_phys);serial_write("AURORA_RING3_MAP_FAIL\n");return 0;}
 for(uint32_t i=0;i<sizeof(probe);i++)((volatile uint8_t*)USER_CODE_VIRT)[i]=probe[i];
 for(uint32_t i=sizeof(probe);i<4096u;i++)((volatile uint8_t*)USER_CODE_VIRT)[i]=0x90;
 passed=0;
 serial_write("AURORA_RING3_ISOLATED_MAP_OK\n");
 uint32_t pid=scheduler_create_user_task(USER_CODE_VIRT,USER_STACK_TOP);
 if(!pid){serial_write("AURORA_USER_PROCESS_FAIL\n");return 0;}
 return 1;
}
