#include <aurora.h>
static int check_private_fds(void){
 int fds[4];uint8_t value;
 if(aurora_read(3,&value,1)>=0||aurora_seek(3,0)>=0||aurora_close(3)>=0)return 1;
 for(int i=0;i<4;i++){fds[i]=aurora_open("/docs/big.dat");if(fds[i]!=i+3)return 2;}
 if(aurora_open("/docs/big.dat")>=0)return 3;
 for(int i=0;i<4;i++)if(aurora_read(fds[i],&value,1)!=1||value!=0)return 4;
 if(aurora_close(fds[1])<0||aurora_open("/docs/big.dat")!=fds[1])return 5;
 /* Deliberately leave all four open: exit must release only this PID's files. */
 return 0;
}
int main(int argc,char**argv){
 if(argc>1&&aurora_streq(argv[1],"fds"))return check_private_fds();
 if(argc>1&&aurora_streq(argv[1],"leak")){if(aurora_seek(3,0)>=0)return 2;return aurora_open("/docs/readtmp.dat")<0?1:0;}
 aurora_memory_info_t memory;
 if(sizeof(memory)!=8||aurora_memory_info(&memory)<0||!memory.managed_kib||memory.managed_kib>128u*1024u||memory.free_kib>memory.managed_kib||!memory.free_kib)return 34;
 if(aurora_memory_info((aurora_memory_info_t*)0)>=0||
    aurora_memory_info((aurora_memory_info_t*)0x100000u)>=0||
    aurora_memory_info((aurora_memory_info_t*)0x50000000u)>=0||
    aurora_memory_info((aurora_memory_info_t*)0xBFFFFFFCu)>=0||
    aurora_memory_info((aurora_memory_info_t*)(uint32_t)&main)>=0)return 35;
 if(aurora_console_clear()>=0||aurora_console_move(1)>=0)return 33;
 uint32_t a,bx=0x12345678u,cx=0xABCDEF01u,dx=0x76543210u,si=0x13579BDFu,di=0x2468ACE0u;
 __asm__ volatile("int $0x81":"=a"(a),"+b"(bx),"+c"(cx),"+d"(dx),"+S"(si),"+D"(di)::"memory","cc");
 if(a||bx!=0x12345678u||cx!=0xABCDEF01u||dx!=0x76543210u||si!=0x13579BDFu||di!=0x2468ACE0u)return 23;
 for(uint32_t i=0;i<8;i++)if(aurora_yield()<0)return 24;
 aurora_clock_t before,after;
 if(aurora_clock((aurora_clock_t*)0x50000000u)>=0||aurora_clock(&before)<0||!before.frequency||before.frequency>1000u)return 25;
 if(aurora_sleep_ms(60001)>=0||aurora_sleep_ms(0)<0||aurora_sleep_ms(20)<0||aurora_clock(&after)<0)return 26;
 if(after.frequency!=before.frequency||(uint32_t)(after.ticks-before.ticks)<(20u*before.frequency+999u)/1000u+1u)return 27;
 static const uint8_t raw[]={65,0,66,10};
 if(aurora_console_write(raw,sizeof(raw))!=(int)sizeof(raw))return 19;
 if(aurora_console_write((void*)0x50000000u,1)>=0||aurora_console_write((void*)0xBFFFFFFFu,2)>=0||aurora_console_write(raw,4097)>=0||aurora_console_write((void*)0,0)!=0)return 20;
 uint8_t b[257];int fd=aurora_open("/docs/big.dat");if(fd<0)return 1;
 if(aurora_read(fd,(void*)0x50000000u,1)>=0)return 2;
 if(aurora_chdir("/")<0)return 3;
 if(aurora_seek(fd,4095)<0||aurora_read(fd,b,3)!=3)return 13;
 for(uint32_t i=0;i<3;i++)if(b[i]!=(uint8_t)((4095+i)%251))return 14;
 if(aurora_seek(fd,5001)>=0||aurora_seek(fd,0xFFFFFFFFu)>=0||aurora_read(fd,b,1)!=1||b[0]!=(uint8_t)(4098%251))return 15;
 if(aurora_seek(fd,5000)<0||aurora_read(fd,b,1)!=0||aurora_seek(fd,0)<0)return 16;
 if(aurora_seek(-1,0)>=0||aurora_seek(2,0)>=0||aurora_seek(7,0)>=0)return 17;
 uint32_t pos=0;int n;
 while((n=aurora_read(fd,b,sizeof(b)))>0){for(int i=0;i<n;i++,pos++)if(b[i]!=(uint8_t)(pos%251u))return 4;}
 if(n<0||pos!=5000||aurora_read(fd,b,0)!=0||aurora_close(fd)<0)return 5;
 int held[4];for(int i=0;i<4;i++){held[i]=aurora_open("/docs/big.dat");if(held[i]!=i+3)return 28;}
 if(aurora_open("/docs/big.dat")>=0)return 29;
 int probe=aurora_spawn("/bin/readchk.elf","fds"),probe_status=-1;if(probe<0)return 30;
 if(aurora_wait_until_exit(probe,&probe_status)!=1||probe_status)return 31;
 for(int i=0;i<4;i++)if(aurora_read(held[i],b,1)!=1||b[0]!=0||aurora_close(held[i])<0)return 32;
 if(aurora_copy("/docs/big.dat","/docs/readtmp.dat")<0)return 6;
 fd=aurora_open("/docs/readtmp.dat");int second=aurora_open("/docs/readtmp.dat");if(fd<0||second<0)return 7;
 if(aurora_write_file("/docs/readtmp.dat","bad",3)>=0||aurora_unlink("/docs/readtmp.dat")>=0||aurora_copy("/docs/bin.dat","/docs/readtmp.dat")>=0)return 8;
 if(aurora_close(fd)<0||aurora_unlink("/docs/readtmp.dat")>=0)return 9;
 if(aurora_read(second,b,1)!=1||b[0]!=0||aurora_close(second)<0||aurora_seek(second,0)>=0)return 10;
 fd=aurora_open("/docs/readtmp.dat");if(fd!=3)return 18;
 int pid=aurora_spawn("/bin/readchk.elf","leak"),status=-1,r;if(pid<0)return 11;
 r=aurora_wait_until_exit(pid,&status);
 if(r<0||status||aurora_read(fd,b,1)!=1||b[0]!=0||aurora_close(fd)<0||aurora_unlink("/docs/readtmp.dat")<0)return 12;
 pid=aurora_spawn("/bin/cat.elf","/docs/big.dat");status=-1;if(pid<0)return 21;
 r=aurora_wait_until_exit(pid,&status);
 if(r<0||status)return 22;
 aurora_syscall3(2,0x41555233u,0,0);return 0;
}
