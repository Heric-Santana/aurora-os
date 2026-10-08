#include <stdint.h>
#include <aurora/io.h>
#include <aurora/interrupts.h>
#include <aurora/serial.h>

struct idt_entry { uint16_t offset_low; uint16_t selector; uint8_t zero; uint8_t type_attr; uint16_t offset_high; } __attribute__((packed));
struct idt_ptr { uint16_t limit; uint32_t base; } __attribute__((packed));
static struct idt_entry idt[256];
extern void irq1_stub(void);

static void io_wait(void){ outb(0x80,0); }
static uint16_t current_cs(void){ uint16_t cs; __asm__ volatile("mov %%cs,%0":"=r"(cs)); return cs; }

static void idt_set_gate(uint8_t n,uint32_t handler,uint16_t selector){
 idt[n].offset_low=handler&0xFFFF; idt[n].selector=selector; idt[n].zero=0;
 idt[n].type_attr=0x8E; idt[n].offset_high=(handler>>16)&0xFFFF;
}
static void pic_remap(void){
 outb(0x20,0x11);io_wait(); outb(0xA0,0x11);io_wait();
 outb(0x21,0x20);io_wait(); outb(0xA1,0x28);io_wait();
 outb(0x21,0x04);io_wait(); outb(0xA1,0x02);io_wait();
 outb(0x21,0x01);io_wait(); outb(0xA1,0x01);io_wait();
 outb(0x21,0xFD); outb(0xA1,0xFF);
}
void interrupts_init(void){
 for(int i=0;i<256;++i)idt[i]=(struct idt_entry){0};
 idt_set_gate(0x21,(uint32_t)irq1_stub,current_cs());
 pic_remap();
 struct idt_ptr p={sizeof(idt)-1,(uint32_t)&idt};
 __asm__ volatile("lidt %0"::"m"(p));
 serial_write("AURORA_IDT_PIC_READY\n");
}
void irq1_handler(void){
 extern void keyboard_handle_irq(void);
 serial_write("AURORA_IRQ1\n");
 keyboard_handle_irq();
 outb(0x20,0x20);
}
