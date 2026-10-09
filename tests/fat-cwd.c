#include "../fs/fat.c"
int ata_read_sector(uint32_t lba,void*buffer){(void)lba;(void)buffer;return 0;}
void serial_write(const char*s){(void)s;}
int main(void){
 fat_cwd_t saved;ready=1;cwd_cluster=7;cwd_depth=1;cwd_stack[0]=7;cp(cwd_names[0],"kernel");
 if(!fat_process_enter(10,&saved)||cwd_cluster||cwd_depth)return 1;
 cwd_cluster=2;cwd_depth=1;cwd_stack[0]=2;cp(cwd_names[0],"docs");
 if(!fat_process_inherit(11))return 2;
 fat_process_leave(10,&saved);
 if(cwd_cluster!=7||cwd_depth!=1||cwd_names[0][0]!='k')return 3;
 if(!fat_process_enter(11,&saved)||cwd_cluster!=2||cwd_depth!=1)return 4;
 cwd_cluster=0;cwd_depth=0;fat_process_leave(11,&saved);
 if(!fat_process_enter(10,&saved)||cwd_cluster!=2||cwd_depth!=1)return 5;
 fat_process_leave(10,&saved);fat_process_release(10);
 if(!fat_process_enter(12,&saved)||cwd_cluster||cwd_depth)return 6;
 fat_process_leave(12,&saved);
 fat_process_release(11);fat_process_release(12);
 for(uint32_t pid=20;pid<28;pid++){if(!fat_process_enter(pid,&saved))return 7;fat_process_leave(pid,&saved);}
 if(fat_process_enter(28,&saved))return 8;
 fat_process_release(20);if(!fat_process_enter(28,&saved))return 9;fat_process_leave(28,&saved);
 return 0;
}
