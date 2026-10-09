#include <stddef.h>
#include <aurora/io.h>
#include <aurora/pci.h>
#include <aurora/shell.h>
#include <aurora/system.h>
#include <aurora/pmm.h>
#include <aurora/paging.h>
#include <aurora/heap.h>
#include <aurora/ata.h>
#include <aurora/fat.h>
#include <aurora/terminal.h>
#include <aurora/serial.h>
#include <aurora/pit.h>
#include <aurora/scheduler.h>
#include <aurora/elf.h>
#define INPUT_MAX 64
static char input[INPUT_MAX]; static size_t length;
static int streq(const char*a,const char*b){while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;}
static int starts(const char*a,const char*b){while(*b&&*a==*b){a++;b++;}return *b==0;}
static void prompt(void){terminal_write("aurora> ");}
static void execute(void){input[length]=0;
 if(length==0){}
 else if(streq(input,"help")){terminal_write("help clear version about cpuinfo meminfo pmmtest paging pagingtest heaptest timer timertest sched tasks schedtest diskinfo read0 ls cat <file> cd <dir> pwd touch <file> mkdir <dir> write <file> <text> rm <file> rmdir <dir> exec <file.elf> lspci reboot halt\n");serial_write("AURORA_CMD_HELP_OK\n");}
 else if(streq(input,"clear"))terminal_clear();
 else if(streq(input,"version"))terminal_write("Aurora OS 0.6-dev / i386\n");
 else if(streq(input,"about"))terminal_write("Aurora OS - experimental operating system from scratch.\n");
 else if(streq(input,"cpuinfo")){system_print_cpuinfo();serial_write("AURORA_CMD_CPUINFO_OK\n");}
 else if(streq(input,"meminfo")){system_print_meminfo();pmm_print_info();serial_write("AURORA_CMD_MEMINFO_OK\n");}
 else if(streq(input,"pmmtest")){
   uint32_t a=pmm_alloc_page(),b=pmm_alloc_page();
   terminal_write("Allocated pages: ");terminal_write_hex(a);terminal_write(" ");terminal_write_hex(b);terminal_write("\n");
   if(a&&b&&a!=b&&a<0x08000000u&&b<0x08000000u){uint32_t before=pmm_free_pages();pmm_free_page(a);pmm_free_page(b);uint32_t after=pmm_free_pages();if(after==before+2){terminal_write("PMM allocation test: OK\n");serial_write("AURORA_CMD_PMMTEST_OK\n");}else terminal_write("PMM free test: FAIL\n");}
   else terminal_write("PMM allocation test: FAIL\n");
 }
 else if(streq(input,"paging")){
   terminal_write("Paging: ");terminal_write(paging_enabled()?"enabled":"disabled");terminal_write("\nCR3 directory: ");terminal_write_hex(paging_directory_address());terminal_write("\n");
   if(paging_enabled())serial_write("AURORA_CMD_PAGING_OK\n");
 }
 else if(streq(input,"pagingtest")){
   if(paging_self_test()){terminal_write("Dynamic paging test: OK\n");serial_write("AURORA_CMD_PAGINGTEST_OK\n");}
   else terminal_write("Dynamic paging test: FAIL\n");
 }
 else if(streq(input,"timer")){terminal_write("PIT frequency: ");terminal_write_dec(pit_frequency());terminal_write(" Hz\nTicks: ");terminal_write_dec(pit_ticks());terminal_write("\n");serial_write("AURORA_CMD_TIMER_OK\n");}
 else if(streq(input,"timertest")){if(pit_self_test()){terminal_write("PIT timer test: OK\n");serial_write("AURORA_CMD_TIMERTEST_OK\n");}else terminal_write("PIT timer test: FAIL\n");}
 else if(streq(input,"sched")){terminal_write("Scheduler switches: ");terminal_write_dec(scheduler_switches());terminal_write("\n");serial_write("AURORA_CMD_SCHED_OK\n");}
 else if(streq(input,"tasks")){terminal_write("Tasks: ");terminal_write_dec(scheduler_task_count());terminal_write(" Current PID: ");terminal_write_dec(scheduler_current_pid());terminal_write("\n");serial_write("AURORA_CMD_TASKS_OK\n");}
 else if(streq(input,"schedtest")){if(scheduler_self_test()){terminal_write("Preemptive scheduler test: OK\n");serial_write("AURORA_CMD_SCHEDTEST_OK\n");}else terminal_write("Preemptive scheduler test: FAIL\n");}
 else if(streq(input,"heaptest")){
   if(heap_self_test()){terminal_write("Kernel heap test: OK\n");serial_write("AURORA_CMD_HEAPTEST_OK\n");}
   else terminal_write("Kernel heap test: FAIL\n");
 }
 else if(streq(input,"diskinfo")){ata_print_info();if(ata_present())serial_write("AURORA_CMD_DISKINFO_OK\n");}
 else if(streq(input,"read0")){uint8_t sector[512];if(ata_read_sector(0,sector)){terminal_write("LBA0 signature: ");terminal_write_hex(((uint32_t)sector[510]<<8)|sector[511]);terminal_write("\n");serial_write("AURORA_CMD_READ0_OK\n");}else terminal_write("ATA read failed.\n");}
 else if(streq(input,"ls")){if(!fat_list_root())terminal_write("Directory unavailable.\n");}
 else if(starts(input,"cat ")){if(!fat_cat(input+4))terminal_write("File not found.\n");}
 else if(starts(input,"cd ")){if(!fat_cd(input+3))terminal_write("Directory not found.\n");}
 else if(streq(input,"pwd"))fat_pwd();
 else if(starts(input,"touch ")){if(!fat_touch(input+6))terminal_write("touch failed.\n");}
 else if(starts(input,"mkdir ")){if(!fat_mkdir(input+6))terminal_write("mkdir failed.\n");}
 else if(starts(input,"write ")){char *p=input+6;while(*p&&*p!=' ')p++;if(!*p)terminal_write("usage: write <file> <text>\n");else{*p=0;if(!fat_write_file(input+6,p+1))terminal_write("write failed.\n");}}
 else if(starts(input,"rmdir ")){if(!fat_rmdir(input+6))terminal_write("rmdir failed.\n");}
 else if(starts(input,"rm ")){if(!fat_rm(input+3))terminal_write("rm failed.\n");}
 else if(starts(input,"exec ")){char *cmd=input+5;while(*cmd==' ')cmd++;char *args=cmd;while(*args&&*args!=' ')args++;if(*args){*args=0;args++;while(*args==' ')args++;}else args=0;int pid=elf_load_process_args(cmd,args);if(pid){terminal_write("Started PID ");terminal_write_dec((uint32_t)pid);terminal_write("\n");serial_write("AURORA_CMD_EXEC_OK\n");}else terminal_write("exec failed.\n");}
 else if(streq(input,"lspci"))pci_scan();
 else if(streq(input,"reboot")){terminal_write("Rebooting...\n");while(inb(0x64)&2){}outb(0x64,0xFE);}
 else if(streq(input,"halt")){terminal_write("System halted.\n");__asm__ volatile("cli");for(;;)__asm__ volatile("hlt");}
 else{terminal_write("Unknown command: ");terminal_write(input);terminal_write("\nType 'help'.\n");}
 length=0;prompt();}
void shell_init(void){length=0;terminal_write("\nAurora Shell ready. Type 'help'.\n");serial_write("AURORA_SHELL_READY\n");prompt();}
void shell_input(char c){if(c=='\n'){terminal_write("\n");execute();return;}if(c=='\b'){if(length){--length;terminal_backspace();}return;}if(c=='\t')return;if(length<INPUT_MAX-1){input[length++]=c;terminal_putc(c);}}
