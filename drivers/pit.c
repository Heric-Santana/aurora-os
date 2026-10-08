#include <stdint.h>
#include <aurora/io.h>
#include <aurora/pit.h>
#include <aurora/serial.h>
#define PIT_BASE 1193182u
static volatile uint32_t ticks;static uint32_t frequency;
void pit_init(uint32_t hz){if(hz<19)hz=19;if(hz>1000)hz=1000;uint32_t d=PIT_BASE/hz;if(d<1)d=1;if(d>65535)d=65535;frequency=PIT_BASE/d;ticks=0;outb(0x43,0x36);outb(0x40,(uint8_t)(d&0xFF));outb(0x40,(uint8_t)(d>>8));serial_write("AURORA_PIT_READY\n");}
void pit_handle_irq(void){ticks++;if(ticks==1)serial_write("AURORA_IRQ0\n");}
uint32_t pit_ticks(void){return ticks;}uint32_t pit_frequency(void){return frequency;}
int pit_self_test(void){uint32_t a=ticks;/* Interrupts are enabled in the shell. Wait for at least one hardware tick; the volatile counter is updated by IRQ0. */for(volatile uint32_t spin=0;spin<250000000u;spin++){if(ticks!=a){serial_write("AURORA_PIT_TICK_OK\n");return 1;}__asm__ volatile("pause");}serial_write("AURORA_PIT_TICK_FAIL\n");return 0;}
