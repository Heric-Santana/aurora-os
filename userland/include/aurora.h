#ifndef AURORA_USERLIB_H
#define AURORA_USERLIB_H
#include <stdint.h>
/* Aurora i386 syscall ABI: eax=number, ebx/ecx/edi=args, eax=result. */
static inline int32_t aurora_syscall3(uint32_t n,uint32_t a,uint32_t b,uint32_t c){
 uint32_t result;
 __asm__ volatile("int $0x80":"=a"(result):"a"(n),"b"(a),"c"(b),"D"(c):"memory","cc");
 return (int32_t)result;
}
/* Dedicated scheduling trap uses the IRQ saved-context layout. */
static inline int32_t aurora_yield(void){int32_t result;__asm__ volatile("int $0x81":"=a"(result)::"memory","cc");return result;}
typedef struct{uint32_t ticks,frequency;} aurora_clock_t;
typedef struct{uint32_t managed_kib,free_kib;} aurora_memory_info_t;
static inline int32_t aurora_memory_info(aurora_memory_info_t*out){return aurora_syscall3(27,(uint32_t)out,0,0);}
static inline int32_t aurora_clock(aurora_clock_t*clock){return aurora_syscall3(24,(uint32_t)clock,0,0);}
/* Short cooperative delay, rounded up with an extra tick for the initial phase. */
static inline int32_t aurora_sleep_ms(uint32_t milliseconds){
 if(milliseconds>60000u)return -1;
 if(!milliseconds)return 0;
 aurora_clock_t start,now;if(aurora_clock(&start)<0||!start.frequency||start.frequency>1000u)return -1;
 uint32_t duration=(milliseconds*start.frequency+999u)/1000u+1u;
 do{if(aurora_yield()<0||aurora_clock(&now)<0)return -1;}while((uint32_t)(now.ticks-start.ticks)<duration);
 return 0;
}
static inline int32_t aurora_getpid(void){return aurora_syscall3(2,0,0,0);}
static inline int32_t aurora_puts(const char*s){return aurora_syscall3(1,(uint32_t)s,0,0);}
/* Console output by byte count, including embedded NUL; max 4096/call. */
static inline int32_t aurora_console_write(const void*buffer,uint32_t count){return aurora_syscall3(23,(uint32_t)buffer,count,0);}
/* Each process owns up to four read descriptors, numbered 3 through 6. */
static inline int32_t aurora_open(const char*path){return aurora_syscall3(3,(uint32_t)path,0,0);}
/* Reads advance the descriptor; calls may return at most 4096 bytes. */
static inline int32_t aurora_read(int fd,void*buf,uint32_t count){return aurora_syscall3(4,(uint32_t)fd,count,(uint32_t)buf);}
/* Absolute byte position in [0, file size]; returns 0 or -1. */
static inline int32_t aurora_seek(int fd,uint32_t position){return aurora_syscall3(22,(uint32_t)fd,position,0);}
static inline int32_t aurora_close(int fd){return aurora_syscall3(5,(uint32_t)fd,0,0);}
/* Overwrites or creates a FAT16 file; currently limited to 4096 bytes/call. */
static inline int32_t aurora_write_file(const char*path,const void*buf,uint32_t count){return aurora_syscall3(6,(uint32_t)path,(uint32_t)buf,count);}
/* Reads advance the descriptor; calls may return at most 4096 bytes. */
static inline int32_t aurora_readdir(const char*path,void*buf,uint32_t count){return aurora_syscall3(7,(uint32_t)path,(uint32_t)buf,count);}
#define AURORA_SPAWN_PROCESS_LIMIT (-2)
static inline int32_t aurora_spawn(const char*path,const char*args){return aurora_syscall3(8,(uint32_t)path,(uint32_t)args,0);}
/* Arrow events in the console byte stream; ordinary text remains ASCII. */
#define AURORA_KEY_UP 0x11
#define AURORA_KEY_DOWN 0x12
#define AURORA_KEY_LEFT 0x13
#define AURORA_KEY_RIGHT 0x14
#define AURORA_KEY_HOME 0x15
#define AURORA_KEY_END 0x16
#define AURORA_KEY_DELETE 0x17
#define AURORA_CTRL_A 0x01
#define AURORA_CTRL_C 0x03
#define AURORA_CTRL_E 0x05
#define AURORA_CTRL_L 0x0C
/* Only the current console owner may clear the terminal. */
static inline int32_t aurora_console_move(int32_t delta){return aurora_syscall3(26,(uint32_t)delta,0,0);}
static inline int32_t aurora_console_clear(void){return aurora_syscall3(25,0,0,0);}
/* Console owner only: VGA foreground 0..15 on a black background. */
static inline int32_t aurora_console_color(uint32_t foreground){return aurora_syscall3(28,foreground,0,0);}
typedef struct{int32_t dx,dy;uint32_t buttons;} aurora_mouse_event_t;
/* Console-owner event stream: 1=event, 0=empty, -1=error; buttons L/R/M=1/2/4. */
static inline int32_t aurora_mouse_available(void){return aurora_syscall3(29,0,1,0);}
static inline int32_t aurora_mouse_read(aurora_mouse_event_t*out){return aurora_syscall3(29,(uint32_t)out,0,0);}
/* Console-owner pointer overlay: column 0..79, row 0..24, enabled 0 or 1. */
static inline int32_t aurora_console_pointer(uint32_t column,uint32_t row,uint32_t enabled){return aurora_syscall3(30,column,row,enabled);}
static inline int32_t aurora_console_draw(uint32_t column,uint32_t row,uint32_t attribute,const char*text){
 if(!text)return -1;
 struct{uint32_t column,row,attribute,count;char text[80];} request={0};
 request.column=column;request.row=row;request.attribute=attribute;
 while(request.count<80u&&text[request.count]){request.text[request.count]=text[request.count];request.count++;}
 if(request.count==80u&&text[80])return -1;
 return aurora_syscall3(31,(uint32_t)&request,0,0);
}
static inline int32_t aurora_console_read(char*ch){return aurora_syscall3(9,(uint32_t)ch,0,0);}
static inline int32_t aurora_wait(int pid,int*status){return aurora_syscall3(10,(uint32_t)pid,(uint32_t)status,0);}
static inline int32_t aurora_wait_until_exit(int pid,int*status){int r;while((r=aurora_wait(pid,status))==0){if(aurora_yield()<0)return -1;}return r;}
/* Returns 1 and consumes status on exit, 0 on timeout, -1 on error.
 * Timeout leaves the child running and status untouched; 0 ms is a poll. */
static inline int32_t aurora_wait_timeout(int pid,int*status,uint32_t milliseconds){
 if(milliseconds>60000u)return -1;
 int r=aurora_wait(pid,status);if(r!=0||!milliseconds)return r;
 aurora_clock_t start,now;if(aurora_clock(&start)<0||!start.frequency||start.frequency>1000u)return -1;
 uint32_t duration=(milliseconds*start.frequency+999u)/1000u+1u;
 for(;;){
  if(aurora_yield()<0)return -1;
  r=aurora_wait(pid,status);if(r!=0)return r;
  if(aurora_clock(&now)<0||now.frequency!=start.frequency)return -1;
  if((uint32_t)(now.ticks-start.ticks)>=duration)return 0;
 }
}
static inline int32_t aurora_console_mode(int enabled){return aurora_syscall3(11,(uint32_t)enabled,0,0);}
static inline int32_t aurora_chdir(const char*path){return aurora_syscall3(12,(uint32_t)path,0,0);}
static inline int32_t aurora_getcwd(char*buf,uint32_t cap){return aurora_syscall3(13,(uint32_t)buf,cap,0);}
static inline int32_t aurora_touch(const char*path){return aurora_syscall3(14,(uint32_t)path,0,0);}
static inline int32_t aurora_mkdir(const char*path){return aurora_syscall3(15,(uint32_t)path,0,0);}
static inline int32_t aurora_unlink(const char*path){return aurora_syscall3(16,(uint32_t)path,0,0);}
static inline int32_t aurora_rmdir(const char*path){return aurora_syscall3(17,(uint32_t)path,0,0);}
static inline void aurora_exit(uint32_t code){(void)aurora_syscall3(0,code,0,0);for(;;){}}
/* Process state values: unused=0, ready=1, running=2, blocked=3, terminated=4. */
typedef struct{uint32_t pid,parent,state;} aurora_process_t;
static inline int32_t aurora_process_list(aurora_process_t*buffer,uint32_t capacity){return aurora_syscall3(18,(uint32_t)buffer,capacity,0);}
static inline int32_t aurora_kill(uint32_t pid){return aurora_syscall3(19,pid,0,0);}
/* Stop and collect direct children, discarding their exit statuses.
 * Returns the number collected, or -1 if cleanup could not complete. */
static inline int32_t aurora_stop_children(void){
 aurora_process_t children[16];int own=aurora_getpid(),count=aurora_process_list(children,16),collected=0;
 if(own<0||count<0)return -1;
 for(int i=0;i<count;i++)if(children[i].parent==(uint32_t)own){
  int status=0,result=aurora_wait((int)children[i].pid,&status);
  if(result==0){
   (void)aurora_kill(children[i].pid);
   result=aurora_wait((int)children[i].pid,&status);
  }
  if(result!=1)return -1;
  collected++;
 }
 return collected;
}
typedef struct{uint32_t size,type;} aurora_file_info_t;
static inline int32_t aurora_stat(const char*path,aurora_file_info_t*info){return aurora_syscall3(20,(uint32_t)path,(uint32_t)info,0);}
/* Copies regular files sector by sector; directories and self-copies are rejected. */
static inline int32_t aurora_copy(const char*source,const char*destination){return aurora_syscall3(21,(uint32_t)source,(uint32_t)destination,0);}
/* FAT16 8.3 rename within the same directory; open files are protected. */
static inline int32_t aurora_rename(const char*source,const char*destination){return aurora_syscall3(32,(uint32_t)source,(uint32_t)destination,0);}
uint32_t aurora_strlen(const char*s);
int aurora_streq(const char*a,const char*b);
void aurora_memset(void*dst,uint8_t v,uint32_t n);
#endif

