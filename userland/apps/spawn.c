#include <aurora.h>
int main(void){int pid=aurora_spawn("/BIN/ECHO.ELF","spawned from Ring3");if(pid<0){aurora_puts("spawn: failed\n");return 1;}aurora_puts("spawn: child started\n");return 0;}
