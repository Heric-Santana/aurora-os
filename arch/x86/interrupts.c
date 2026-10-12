#include <stdint.h>
#include <aurora/io.h>
#include <aurora/interrupts.h>
#include <aurora/serial.h>
#include <aurora/panic.h>
#include <aurora/terminal.h>
#include <aurora/scheduler.h>
#include <aurora/mouse.h>
struct idt_entry{uint16_t lo,sel;uint8_t zero,attr;uint16_t hi;}__attribute__((packed));
struct idt_ptr{uint16_t limit;uint32_t base;}__attribute__((packed));
static struct idt_entry idt[256];
extern void irq0_stub(void);
extern void irq1_stub(void);
extern void irq12_stub(void);
extern void syscall_stub(void);
extern void user_yield_stub(void);
extern void isr0(void);
extern void isr1(void);
extern void isr2(void);
extern void isr3(void);
extern void isr4(void);
extern void isr5(void);
extern void isr6(void);
extern void isr7(void);
extern void isr8(void);
extern void isr9(void);
extern void isr10(void);
extern void isr11(void);
extern void isr12(void);
extern void isr13(void);
extern void isr14(void);
extern void isr15(void);
extern void isr16(void);
extern void isr17(void);
extern void isr18(void);
extern void isr19(void);
extern void isr20(void);
extern void isr21(void);
extern void isr22(void);
extern void isr23(void);
extern void isr24(void);
extern void isr25(void);
extern void isr26(void);
extern void isr27(void);
extern void isr28(void);
extern void isr29(void);
extern void isr30(void);
extern void isr31(void);
static void wait(void){outb(0x80,0);}
static void gate_attr(uint8_t n,uint32_t h,uint8_t attr){idt[n].lo=h&0xFFFF;idt[n].sel=0x08;idt[n].zero=0;idt[n].attr=attr;idt[n].hi=(h>>16)&0xFFFF;}
static void gate(uint8_t n,uint32_t h){gate_attr(n,h,0x8E);}
static void pic(void){outb(0x20,0x11);wait();outb(0xA0,0x11);wait();outb(0x21,0x20);wait();outb(0xA1,0x28);wait();outb(0x21,4);wait();outb(0xA1,2);wait();outb(0x21,1);wait();outb(0xA1,1);wait();outb(0x21,mouse_present()?0xF8:0xFC);outb(0xA1,mouse_present()?0xEF:0xFF);}
void interrupts_init(void){
 for(int i=0;i<256;i++)idt[i]=(struct idt_entry){0};
 void(*stubs[32])(void)={isr0,isr1,isr2,isr3,isr4,isr5,isr6,isr7,isr8,isr9,isr10,isr11,isr12,isr13,isr14,isr15,isr16,isr17,isr18,isr19,isr20,isr21,isr22,isr23,isr24,isr25,isr26,isr27,isr28,isr29,isr30,isr31};
 for(int i=0;i<32;i++)gate(i,(uint32_t)stubs[i]);
 gate(0x20,(uint32_t)irq0_stub);gate(0x21,(uint32_t)irq1_stub);gate(0x2C,(uint32_t)irq12_stub);gate_attr(0x80,(uint32_t)syscall_stub,0xEE);gate_attr(0x81,(uint32_t)user_yield_stub,0xEE);pic();struct idt_ptr p={sizeof(idt)-1,(uint32_t)idt};__asm__ volatile("lidt %0"::"m"(p));serial_write("AURORA_IDT_EXCEPTIONS_READY\n");
}
uint32_t exception_handler(uint32_t v,uint32_t e,uint32_t ip,uint32_t cs,uint32_t f,uint32_t esp){
 if((cs&3u)==3u&&scheduler_current_is_user()){
  if(v==14){uint32_t cr2;__asm__ volatile("mov %%cr2,%0":"=r"(cr2));serial_write("AURORA_USER_PAGE_FAULT_OK\n");serial_write("AURORA_USER_PF_ADDR=");serial_write_hex(cr2);serial_write("\n");serial_write("AURORA_USER_PF_EIP=");serial_write_hex(ip);serial_write("\n");}
  else serial_write("AURORA_USER_EXCEPTION_KILLED\n");
  scheduler_terminate_status(scheduler_current_pid(),128+(int)v);
  /* scheduler_tick expects ESP at the saved-register frame. The exception
     frame begins eight bytes below that because vector+error precede EIP. */
  return scheduler_tick(esp);
 }
 kernel_panic_exception(v,e,ip,cs,f);return esp;
}
uint32_t irq0_handler(uint32_t esp){extern void pit_handle_irq(void);pit_handle_irq();outb(0x20,0x20);return scheduler_tick(esp);}
void irq1_handler(void){extern void keyboard_handle_irq(void);serial_write("AURORA_IRQ1\n");keyboard_handle_irq();outb(0x20,0x20);}
void irq12_handler(void){extern void keyboard_handle_irq(void);keyboard_handle_irq();outb(0xA0,0x20);outb(0x20,0x20);}


uint32_t user_yield_handler(uint32_t esp){
 uint32_t*frame=(uint32_t*)esp;
 /* PUSHAD saves EAX at index 7, followed by EIP and CS at 8 and 9. */
 if((frame[9]&3u)!=3u||!scheduler_current_is_user()){frame[7]=0xFFFFFFFFu;return esp;}
 frame[7]=0;
 static int reported;if(!reported){serial_write("AURORA_USER_YIELD_OK\n");reported=1;}
 return scheduler_tick(esp);
}
