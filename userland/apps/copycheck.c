#include <aurora.h>
static int check_copy(void){
 static const uint8_t expected[]={0,1,255,128,65,0};uint8_t b[8];aurora_file_info_t info;
 if(aurora_stat("/docs/copy.dat",&info)<0||info.type!=1||info.size!=sizeof(expected))return 0;
 int fd=aurora_open("/docs/copy.dat");if(fd<0)return 0;int n=aurora_read(fd,b,sizeof(b));aurora_close(fd);
 if(n!=(int)sizeof(expected))return 0;
 for(uint32_t i=0;i<sizeof(expected);i++)if(b[i]!=expected[i])return 0;
 return 1;
}
int main(void){
 aurora_file_info_t info;
 if(aurora_stat("/",&info)<0||info.type!=2)return 1;
 if(aurora_stat("/docs/bin.dat",&info)<0||info.size!=6||info.type!=1)return 2;
 if(aurora_write_file("/docs/copy.dat","old",3)<0||aurora_copy("/docs/bin.dat","/docs/copy.dat")<0||!check_copy())return 3;
 if(aurora_copy("/docs/copy.dat","/docs/./copy.dat")>=0||!check_copy())return 4;
 if(aurora_copy("/docs/bin.dat","/docs")>=0)return 5;
 if(aurora_copy("/docs/absent.dat","/docs/new.dat")>=0||aurora_stat("/docs/new.dat",&info)>=0)return 6;
 if(aurora_copy("/docs/big.dat","/docs/large.dat")<0||aurora_stat("/docs/large.dat",&info)<0||info.size!=5000)return 7;
 if(aurora_copy("/docs/edge.dat","/docs/edgecp.dat")<0||aurora_stat("/docs/edgecp.dat",&info)<0||info.size!=4097)return 10;
 if(aurora_copy("/docs/max.dat","/docs/maxcp.dat")<0||aurora_stat("/docs/maxcp.dat",&info)<0||info.size!=4096)return 11;
 if(aurora_copy("/docs/big.dat","/docs/large.dat")<0)return 12;
 if(aurora_copy("/docs/empty.dat","/docs/zero.dat")<0||aurora_stat("/docs/zero.dat",&info)<0||info.size)return 8;
 if(aurora_unlink("/docs/copy.dat")<0||aurora_unlink("/docs/zero.dat")<0)return 9;
 aurora_syscall3(2,0x41555233u,0,0);return 0;
}
