#ifndef AURORA_ATA_H
#define AURORA_ATA_H
#include <stdint.h>
int ata_init(void);
int ata_present(void);
int ata_read_sector(uint32_t lba,void *buffer);\nint ata_write_sector(uint32_t lba,const void *buffer);
void ata_print_info(void);
#endif
