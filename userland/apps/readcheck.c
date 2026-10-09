#include <aurora.h>
int main(int argc,char**argv){
 if(argc>1&&aurora_streq(argv[1],"leak"))return aurora_open("/docs/readtmp.dat")<0?1:0;
 uint8_t b[257];int fd=aurora_open("/docs/big.dat");if(fd<0)return 1;
 if(aurora_read(fd,(void*)0x50000000u,1)>=0)return 2;
 if(aurora_chdir("/")<0)return 3;
 uint32_t pos=0;int n;
 while((n=aurora_read(fd,b,sizeof(b)))>0){for(int i=0;i<n;i++,pos++)if(b[i]!=(uint8_t)(pos%251u))return 4;}
 if(n<0||pos!=5000||aurora_read(fd,b,0)!=0||aurora_close(fd)<0)return 5;
 if(aurora_copy("/docs/big.dat","/docs/readtmp.dat")<0)return 6;
 fd=aurora_open("/docs/readtmp.dat");int second=aurora_open("/docs/readtmp.dat");if(fd<0||second<0)return 7;
 if(aurora_write_file("/docs/readtmp.dat","bad",3)>=0||aurora_unlink("/docs/readtmp.dat")>=0||aurora_copy("/docs/bin.dat","/docs/readtmp.dat")>=0)return 8;
 if(aurora_close(fd)<0||aurora_unlink("/docs/readtmp.dat")>=0)return 9;
 if(aurora_read(second,b,1)!=1||b[0]!=0||aurora_close(second)<0)return 10;
 int pid=aurora_spawn("/bin/readchk.elf","leak"),status=-1,r;if(pid<0)return 11;
 do{r=aurora_wait(pid,&status);}while(r==0);
 if(r<0||status||aurora_unlink("/docs/readtmp.dat")<0)return 12;
 aurora_syscall3(2,0x41555233u,0,0);return 0;
}
