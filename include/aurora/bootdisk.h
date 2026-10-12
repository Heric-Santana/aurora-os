#ifndef AURORA_BOOTDISK_H
#define AURORA_BOOTDISK_H
#include <stdint.h>
int bootdisk_attach(void*image,uint32_t size);
int bootdisk_init(uint32_t multiboot_info);
int bootdisk_present(void);
int bootdisk_read(uint32_t sector,void*buffer);
int bootdisk_write(uint32_t sector,const void*buffer);
#endif
