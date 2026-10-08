#include <stdint.h>
#include <aurora/gdt.h>
#include <aurora/serial.h>
struct gdt_entry {uint16_t limit_low,base_low;uint8_t base_mid,access,gran,base_high;} __attribute__((packed));
struct gdt_ptr {uint16_t limit;uint32_t base;} __attribute__((packed));
struct tss_entry{
 uint32_t prev,esp0,ss0,esp1,ss1,esp2,ss2,cr3,eip,eflags,eax,ecx,edx,ebx,esp,ebp,esi,edi;
 uint32_t es,cs,ss,ds,fs,gs,ldt;uint16_t trap,iomap;
} __attribute__((packed));
static struct gdt_entry gdt[6];
static struct tss_entry tss;
extern void gdt_flush(struct gdt_ptr*);
extern void tss_flush(void);
static void set(int n,uint32_t base,uint32_t limit,uint8_t access,uint8_t gran){
 gdt[n].base_low=base&0xFFFF;gdt[n].base_mid=(base>>16)&0xFF;gdt[n].base_high=(base>>24)&0xFF;
 gdt[n].limit_low=limit&0xFFFF;gdt[n].gran=(limit>>16)&0x0F;gdt[n].gran|=gran&0xF0;gdt[n].access=access;
}
void tss_set_kernel_stack(uint32_t esp0){tss.esp0=esp0;}
void gdt_init(void){
 set(0,0,0,0,0);set(1,0,0xFFFFF,0x9A,0xCF);set(2,0,0xFFFFF,0x92,0xCF);
 set(3,0,0xFFFFF,0xFA,0xCF);set(4,0,0xFFFFF,0xF2,0xCF);
 for(uint32_t i=0;i<sizeof(tss);i++)((uint8_t*)&tss)[i]=0;
 tss.ss0=0x10;tss.iomap=sizeof(tss);
 set(5,(uint32_t)&tss,sizeof(tss)-1,0x89,0x00);
 struct gdt_ptr p={sizeof(gdt)-1,(uint32_t)gdt};gdt_flush(&p);tss_flush();
 serial_write("AURORA_GDT_READY\n");serial_write("AURORA_TSS_READY\n");
}
