#include <stdint.h>
#include <aurora/paging.h>
#include <aurora/pmm.h>
#include <aurora/serial.h>
#include <aurora/usermode.h>
#include <aurora/scheduler.h>
#include <aurora/terminal.h>
#include <aurora/mouse.h>
#include <aurora/fat.h>
#include <aurora/elf.h>
#include <aurora/keyboard.h>
#include <aurora/pit.h>
#define USER_CODE_VIRT  0x40000000u
#define USER_STACK_VIRT 0x40001000u
#define USER_STACK_TOP  0x40002000u
static volatile int passed;
#define USER_FILE_BUFFER 4096u
#define USER_FD_MAX 4u
#define USER_FD_TOTAL FAT_OPEN_MAX
typedef struct{uint8_t used,number;uint32_t owner,size,pos;fat_file_ref_t ref;} user_fd_t;
static user_fd_t user_fds[USER_FD_TOTAL];
static user_fd_t*user_fd_lookup(uint32_t owner,uint32_t number){
 if(number<3u||number>=3u+USER_FD_MAX)return 0;
 for(uint32_t i=0;i<USER_FD_TOTAL;i++)if(user_fds[i].used&&user_fds[i].owner==owner&&user_fds[i].number==number)return &user_fds[i];
 return 0;
}
static uint8_t user_write_buffer[USER_FILE_BUFFER];
static uint32_t console_owner;
void usermode_close_process_files(uint32_t pid){
 fat_process_release(pid);
 if(console_owner==pid){terminal_pointer(0,0,0);console_owner=0;keyboard_set_user_console(0);serial_write("AURORA_CONSOLE_OWNER_RELEASED_OK\n");}
 for(uint32_t i=0;i<USER_FD_TOTAL;i++)if(user_fds[i].used&&user_fds[i].owner==pid){
  fat_file_close(&user_fds[i].ref);user_fds[i].used=0;user_fds[i].owner=0;user_fds[i].size=0;user_fds[i].pos=0;
 }
}
static int user_address_ok(uint32_t address){return address>=0x40000000u&&address<0xC0000000u;}
static int user_range_ok(uint32_t address,uint32_t len,int write){
 if(!len)return 1;
 if(!user_address_ok(address)||len-1u>0xBFFFFFFFu-address)return 0;
 uint32_t last=(address+len-1u)&~4095u;
 for(uint32_t page=address&~4095u;;page+=4096u){
  if(!paging_user_access(paging_current_address_space(),page,write))return 0;
  if(page==last)return 1;
 }
}
static int copy_from_user(void*dst,uint32_t src,uint32_t len){
 uint8_t*d=(uint8_t*)dst;if(!d||!user_range_ok(src,len,0))return 0;
 for(uint32_t i=0;i<len;i++){uint32_t a=src+i;if(!user_address_ok(a))return 0;uint32_t phys=paging_get_physical_in(paging_current_address_space(),a);if(!phys)return 0;d[i]=*(volatile uint8_t*)phys;}
 return 1;
}
static int copy_to_user(uint32_t dst,const void*src,uint32_t len){
 const uint8_t*s=(const uint8_t*)src;if(!s||!user_range_ok(dst,len,1))return 0;
 for(uint32_t i=0;i<len;i++){uint32_t a=dst+i;if(!user_address_ok(a))return 0;uint32_t phys=paging_get_physical_in(paging_current_address_space(),a);if(!phys)return 0;*(volatile uint8_t*)phys=s[i];}
 return 1;
}
static int copy_from_user_byte(uint32_t address,uint8_t*out){return copy_from_user(out,address,1u);}
static int copy_user_path(char*out,uint32_t src,uint32_t cap){
 if(!out||cap<2u)return 0;
 for(uint32_t i=0;i<cap-1u;i++){uint8_t ch;if(!copy_from_user_byte(src+i,&ch))return 0;out[i]=(char)ch;if(!ch)return 1;}
 out[cap-1u]=0;return 0;
}
static uint32_t syscall_dispatch_inner(uint32_t number,uint32_t arg,uint32_t arg2,uint32_t arg3,uint32_t cs){
 if((cs&3u)!=3u||!scheduler_current_is_user())return 0xFFFFFFFFu;
 if(number==0u){serial_write("AURORA_SYSCALL_EXIT_OK\n");serial_write("AURORA_EXIT_STATUS ");serial_write_hex(arg);serial_write("\n");scheduler_terminate_status(scheduler_current_pid(),(int)arg);return 0;}
 if(number==1u){uint32_t n=0;uint8_t ch;if(arg<0x40000000u||arg>=0xC0000000u){serial_write("AURORA_SYSCALL_BAD_USER_PTR_OK\n");return 0xFFFFFFFFu;}while(n<256u){if(!copy_from_user_byte(arg+n,&ch)){serial_write("AURORA_SYSCALL_BAD_USER_PTR_OK\n");return 0xFFFFFFFFu;}if(!ch)break;terminal_putc((char)ch);n++;}serial_write("AURORA_SYSCALL_WRITE_OK\n");return n;}
 if(number==2u){if(arg==0x41555233u){passed=1;serial_write("AURORA_RING3_OK\n");serial_write("AURORA_USER_PROCESS_SYSCALL_OK\n");}serial_write("AURORA_SYSCALL_GETPID_OK\n");if(arg==0x41555453u)serial_write("AURORA_APP_SUITE_OK\n");return scheduler_current_pid();}
 if(number==3u){
  char path[64];if(!copy_user_path(path,arg,sizeof(path)))return 0xFFFFFFFFu;
  uint32_t owner=scheduler_current_pid(),fd;
  for(fd=3u;fd<3u+USER_FD_MAX;fd++)if(!user_fd_lookup(owner,fd))break;
  if(fd==3u+USER_FD_MAX)return 0xFFFFFFFFu;
  for(uint32_t i=0;i<USER_FD_TOTAL;i++)if(!user_fds[i].used){
   if(!fat_file_open(path,&user_fds[i].ref))return 0xFFFFFFFFu;
   user_fds[i].used=1;user_fds[i].number=(uint8_t)fd;user_fds[i].owner=owner;
   user_fds[i].size=user_fds[i].ref.size;user_fds[i].pos=0;
   serial_write("AURORA_SYSCALL_OPEN_OK\n");return fd;
  }
  return 0xFFFFFFFFu;
 }
 if(number==4u){user_fd_t*f=user_fd_lookup(scheduler_current_pid(),arg);if(!f)return 0xFFFFFFFFu;uint32_t count=arg2;if(count>USER_FILE_BUFFER)count=USER_FILE_BUFFER;if(count>f->size-f->pos)count=f->size-f->pos;if(!count)return 0;if(!user_range_ok(arg3,count,1)||!fat_file_read(&f->ref,f->pos,user_write_buffer,count,&count)||!copy_to_user(arg3,user_write_buffer,count))return 0xFFFFFFFFu;f->pos+=count;serial_write("AURORA_SYSCALL_READ_OK\n");return count;}
 if(number==6u){char path[64];if(arg3>USER_FILE_BUFFER||!copy_user_path(path,arg,sizeof(path)))return 0xFFFFFFFFu;if(arg3&&!copy_from_user(user_write_buffer,arg2,arg3))return 0xFFFFFFFFu;if(!fat_write_bytes(path,user_write_buffer,arg3))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_FILE_WRITE_OK\n");return arg3;}
 if(number==7u){char path[64];uint32_t size=0;if(arg3>USER_FILE_BUFFER||!copy_user_path(path,arg,sizeof(path)))return 0xFFFFFFFFu;if(!fat_list_dir_text(path,(char*)user_write_buffer,sizeof(user_write_buffer),&size))return 0xFFFFFFFFu;if(size>arg3)size=arg3;if(size&&!copy_to_user(arg2,user_write_buffer,size))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_READDIR_OK\n");return size;}
 if(number==8u){if(!scheduler_user_slot_available())return 0xFFFFFFFEu;char path[64],args[256];if(!copy_user_path(path,arg,sizeof(path)))return 0xFFFFFFFFu;args[0]=0;if(arg2&&!copy_user_path(args,arg2,sizeof(args)))return 0xFFFFFFFFu;int pid=elf_load_process_args(path,arg2?args:0);if(!pid)return 0xFFFFFFFFu;if(!fat_process_inherit((uint32_t)pid)||!scheduler_adopt_user_child((uint32_t)pid)){scheduler_terminate((uint32_t)pid);return 0xFFFFFFFFu;}serial_write("AURORA_SYSCALL_SPAWN_OK\n");return (uint32_t)pid;}
 if(number==9u){if(console_owner!=scheduler_current_pid()){serial_write("AURORA_CONSOLE_ACCESS_DENIED_OK\n");return 0xFFFFFFFFu;}if(!user_range_ok(arg,1u,1))return 0xFFFFFFFFu;char ch;if(!keyboard_read_char(&ch))return 0;if(!copy_to_user(arg,&ch,1u))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_CONSOLE_READ_OK\n");return 1;}
 if(number==10u){int status=0;if(arg2&&!user_range_ok(arg2,sizeof(status),1))return 0xFFFFFFFFu;int result=scheduler_wait_status(arg,&status);if(result<=0)return (uint32_t)result;if(arg2&&!copy_to_user(arg2,&status,sizeof(status)))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_WAIT_OK\n");return 1;}
 if(number==11u){
  uint32_t pid=scheduler_current_pid();
  if((arg&&console_owner&&console_owner!=pid)||(!arg&&console_owner!=pid)){serial_write("AURORA_CONSOLE_ACCESS_DENIED_OK\n");return 0xFFFFFFFFu;}
  if(!arg)terminal_pointer(0,0,0);
  console_owner=arg?pid:0;keyboard_set_user_console(arg?1:0);
  serial_write("AURORA_SYSCALL_CONSOLE_MODE_OK\n");return 0;
 }
 if(number==12u){char path[64];if(!copy_user_path(path,arg,sizeof(path))||!fat_cd(path))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_CHDIR_OK\n");return 0;}
 if(number==13u){uint32_t cap=arg2;if(!cap||cap>256u||!fat_getcwd_text((char*)user_write_buffer,cap))return 0xFFFFFFFFu;uint32_t n=0;while(n+1u<cap&&user_write_buffer[n])n++;n++;if(!copy_to_user(arg,user_write_buffer,n))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_GETCWD_OK\n");return n;}
 if(number==14u){char path[64];if(!copy_user_path(path,arg,sizeof(path))||!fat_touch(path))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_TOUCH_OK\n");return 0;}
 if(number==15u){char path[64];if(!copy_user_path(path,arg,sizeof(path))||!fat_mkdir(path))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_MKDIR_OK\n");return 0;}
 if(number==16u){char path[64];if(!copy_user_path(path,arg,sizeof(path))||!fat_rm(path))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_UNLINK_OK\n");return 0;}
 if(number==17u){char path[64];if(!copy_user_path(path,arg,sizeof(path))||!fat_rmdir(path))return 0xFFFFFFFFu;serial_write("AURORA_SYSCALL_RMDIR_OK\n");return 0;}
 if(number==18u){
  aurora_process_t snapshot[16];if(!arg2||arg2>16u)return 0xFFFFFFFFu;
  uint32_t n=scheduler_process_snapshot(snapshot,arg2);
  if(!copy_to_user(arg,snapshot,n*sizeof(snapshot[0])))return 0xFFFFFFFFu;
  serial_write("AURORA_SYSCALL_PROCESS_LIST_OK\n");return n;
 }
 if(number==19u){
  if(!scheduler_kill_user_child(arg)){serial_write("AURORA_SYSCALL_KILL_DENIED_OK\n");return 0xFFFFFFFFu;}
  serial_write("AURORA_SYSCALL_KILL_OK\n");return 0;
 }
 if(number==20u){
  char path[64];aurora_file_info_t info;
  if(!copy_user_path(path,arg,sizeof(path))||!fat_stat(path,&info)||!copy_to_user(arg2,&info,sizeof(info)))return 0xFFFFFFFFu;
  serial_write("AURORA_SYSCALL_STAT_OK\n");return 0;
 }
 if(number==21u){
  char source[64],destination[64];
  if(!copy_user_path(source,arg,sizeof(source))||!copy_user_path(destination,arg2,sizeof(destination))||!fat_copy_file(source,destination))return 0xFFFFFFFFu;
  serial_write("AURORA_SYSCALL_COPY_OK\n");return 0;
 }
 if(number==32u){
  char source[64],destination[64];
  if(!copy_user_path(source,arg,sizeof(source))||!copy_user_path(destination,arg2,sizeof(destination))||!fat_rename(source,destination))return 0xFFFFFFFFu;
  serial_write("AURORA_SYSCALL_RENAME_OK\n");return 0;
 }
 if(number==31u){
  if(console_owner!=scheduler_current_pid()){serial_write("AURORA_CONSOLE_ACCESS_DENIED_OK\n");return 0xFFFFFFFFu;}
  struct{uint32_t column,row,attribute,count;char text[80];} request;
  if(!copy_from_user(&request,arg,sizeof(request))||!terminal_draw(request.column,request.row,request.attribute,request.text,request.count))return 0xFFFFFFFFu;
  serial_write("AURORA_CONSOLE_DRAW_OK\n");return 0;
 }
 if(number==30u){
  if(console_owner!=scheduler_current_pid()){serial_write("AURORA_CONSOLE_ACCESS_DENIED_OK\n");return 0xFFFFFFFFu;}
  if(!terminal_pointer(arg,arg2,arg3))return 0xFFFFFFFFu;
  serial_write("AURORA_CONSOLE_POINTER_OK\n");return 0;
 }
 if(number==29u){
  if(console_owner!=scheduler_current_pid()){serial_write("AURORA_CONSOLE_ACCESS_DENIED_OK\n");return 0xFFFFFFFFu;}
  if(arg2==1u)return (uint32_t)mouse_present();
  if(arg2||!user_range_ok(arg,sizeof(mouse_event_t),1))return 0xFFFFFFFFu;
  mouse_event_t event;if(!mouse_peek(&event))return 0;
  if(!copy_to_user(arg,&event,sizeof(event)))return 0xFFFFFFFFu;
  mouse_consume();serial_write("AURORA_SYSCALL_MOUSE_READ_OK\n");return 1;
 }
 if(number==28u){
  if(console_owner!=scheduler_current_pid()){serial_write("AURORA_CONSOLE_ACCESS_DENIED_OK\n");return 0xFFFFFFFFu;}
  if(arg>15u)return 0xFFFFFFFFu;
  terminal_set_color((uint8_t)arg);serial_write("AURORA_SYSCALL_CONSOLE_COLOR_OK\n");return 0;
 }
 if(number==26u){
  if(console_owner!=scheduler_current_pid()||!terminal_move((int32_t)arg))return 0xFFFFFFFFu;
  return 0;
 }
 if(number==27u){
  /* A value-only snapshot; the syscall runs with interrupts disabled. */
  uint32_t memory[2]={pmm_total_pages()*4u,pmm_free_pages()*4u};
  if(memory[1]>memory[0]||!copy_to_user(arg,memory,sizeof(memory)))return 0xFFFFFFFFu;
  serial_write("AURORA_SYSCALL_MEMORY_INFO_OK\n");return 0;
 }
 if(number==25u){
  if(console_owner!=scheduler_current_pid()){serial_write("AURORA_CONSOLE_ACCESS_DENIED_OK\n");return 0xFFFFFFFFu;}
  terminal_clear();serial_write("AURORA_SYSCALL_CONSOLE_CLEAR_OK\n");return 0;
 }
 if(number==24u){
  uint32_t clock[2]={pit_ticks(),pit_frequency()};
  if(!clock[1]||!copy_to_user(arg,clock,sizeof(clock)))return 0xFFFFFFFFu;
  return 0;
 }
 if(number==23u){
  if(arg2>USER_FILE_BUFFER)return 0xFFFFFFFFu;
  if(!arg2)return 0;
  /* Copy the entire range before producing output: errors print no prefix. */
  if(!copy_from_user(user_write_buffer,arg,arg2))return 0xFFFFFFFFu;
  for(uint32_t i=0;i<arg2;i++)terminal_putc((char)user_write_buffer[i]);
  serial_write("AURORA_SYSCALL_CONSOLE_WRITE_OK\n");return arg2;
 }
 /* Absolute read position: EOF is valid; failed seeks preserve the offset. */
 if(number==22u){
  user_fd_t*f=user_fd_lookup(scheduler_current_pid(),arg);
  if(!f||arg2>f->size)return 0xFFFFFFFFu;
  f->pos=arg2;serial_write("AURORA_SYSCALL_SEEK_OK\n");return 0;
 }
 if(number==5u){user_fd_t*f=user_fd_lookup(scheduler_current_pid(),arg);if(!f)return 0xFFFFFFFFu;fat_file_close(&f->ref);f->used=0;f->owner=f->size=f->pos=0;serial_write("AURORA_SYSCALL_CLOSE_OK\n");return 0;}
 return 0xFFFFFFFFu;
}
/* Syscall gates disable interrupts, so FAT's temporary context cannot be
   observed by the recovery-console IRQ or another process mid-operation. */
uint32_t usermode_syscall_dispatch(uint32_t number,uint32_t arg,uint32_t arg2,uint32_t arg3,uint32_t cs){
 if((cs&3u)!=3u||!scheduler_current_is_user())return 0xFFFFFFFFu;
 int filesystem=number==3u||number==6u||number==7u||number==8u||number==20u||number==21u||number==32u||(number>=12u&&number<=17u);
 if(!filesystem)return syscall_dispatch_inner(number,arg,arg2,arg3,cs);
 uint32_t pid=scheduler_current_pid();fat_cwd_t saved;
 if(!fat_process_enter(pid,&saved))return 0xFFFFFFFFu;
 uint32_t result=syscall_dispatch_inner(number,arg,arg2,arg3,cs);
 fat_process_leave(pid,&saved);return result;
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

