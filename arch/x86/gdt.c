#include <stdint.h>
#include <aurora/gdt.h>
#include <aurora/serial.h>
struct gdt_entry {uint16_t limit_low,base_low;uint8_t base_mid,access,gran,base_high;} __attribute__((packed));
struct gdt_ptr {uint16_t limit;uint32_t base;} __attribute__((packed));
static struct gdt_entry gdt[3];
extern void gdt_flush(struct gdt_ptr*);
static void set(int n,uint32_t base,uint32_t limit,uint8_t access,uint8_t gran){
 gdt[n].base_low=base&0xFFFF;gdt[n].base_mid=(base>>16)&0xFF;gdt[n].base_high=(base>>24)&0xFF;
 gdt[n].limit_low=limit&0xFFFF;gdt[n].gran=(limit>>16)&0x0F;gdt[n].gran|=gran&0xF0;gdt[n].access=access;
}
void gdt_init(void){
 set(0,0,0,0,0);set(1,0,0xFFFFF,0x9A,0xCF);set(2,0,0xFFFFF,0x92,0xCF);
 struct gdt_ptr p={sizeof(gdt)-1,(uint32_t)gdt};gdt_flush(&p);serial_write("AURORA_GDT_READY\n");
}
