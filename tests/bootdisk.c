#include <string.h>
#include "../drivers/bootdisk.c"
static uint8_t image[2048],buffer[512];
static void prepare(void){memset(image,0,sizeof(image));image[450]=6;image[454]=1;image[458]=3;image[510]=0x55;image[511]=0xAA;image[512+12]=2;image[512+510]=0x55;image[512+511]=0xAA;}
int main(void){
 prepare();if(!bootdisk_attach(image,sizeof(image))||!bootdisk_present())return 1;
 memset(buffer,0x5A,sizeof(buffer));if(!bootdisk_write(3,buffer))return 2;
 memset(buffer,0,sizeof(buffer));if(!bootdisk_read(3,buffer))return 3;
 for(uint32_t i=0;i<512;i++)if(buffer[i]!=0x5A)return 4;
 if(bootdisk_read(4,buffer)||bootdisk_write(0xFFFFFFFFu,buffer)||bootdisk_read(0,0)||bootdisk_write(0,0))return 5;
 if(bootdisk_attach(0,sizeof(image))||bootdisk_present()||bootdisk_attach(image,sizeof(image)-1))return 6;
 prepare();image[458]=4;if(bootdisk_attach(image,sizeof(image)))return 7;
 prepare();image[454]=0xFF;image[455]=0xFF;image[456]=0xFF;image[457]=0xFF;if(bootdisk_attach(image,sizeof(image)))return 8;
 prepare();image[511]=0;if(bootdisk_attach(image,sizeof(image)))return 9;
 prepare();image[512+12]=4;if(bootdisk_attach(image,sizeof(image)))return 10;
 return 0;
}
