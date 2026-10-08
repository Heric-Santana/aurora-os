#include <stdint.h>
#include <aurora/panic.h>
#include <aurora/terminal.h>
#include <aurora/serial.h>
static const char *names[32]={"Divide Error","Debug","NMI","Breakpoint","Overflow","BOUND","Invalid Opcode","Device Not Available","Double Fault","Coprocessor","Invalid TSS","Segment Not Present","Stack Fault","General Protection Fault","Page Fault","Reserved","x87 FP","Alignment Check","Machine Check","SIMD FP","Virtualization","Control Protection","Reserved","Reserved","Reserved","Reserved","Reserved","Reserved","Hypervisor","VMM Communication","Security","Reserved"};
void kernel_panic_exception(uint32_t v,uint32_t e,uint32_t ip,uint32_t cs,uint32_t flags){
 __asm__ volatile("cli");
 terminal_write("\n*** AURORA KERNEL PANIC ***\nException: ");terminal_write_dec(v);
 if(v<32){terminal_write(" - ");terminal_write(names[v]);}
 terminal_write("\nError: ");terminal_write_hex(e);terminal_write("\nEIP: ");terminal_write_hex(ip);
 terminal_write("\nCS: ");terminal_write_hex(cs);terminal_write("\nEFLAGS: ");terminal_write_hex(flags);
 if(v==14){uint32_t cr2;__asm__ volatile("mov %%cr2,%0":"=r"(cr2));terminal_write("\nCR2: ");terminal_write_hex(cr2);}
 terminal_write("\nSystem halted.\n");serial_write("AURORA_KERNEL_PANIC\n");
 for(;;)__asm__ volatile("hlt");
}
