BITS 32
section .text
extern exception_handler
extern irq0_handler
extern irq1_handler
extern irq12_handler
extern user_yield_handler
extern usermode_syscall_dispatch
global irq0_stub
global irq1_stub
global irq12_stub
global syscall_stub
global user_yield_stub
%macro ISR_NOERR 1
global isr%1
isr%1: push dword 0
 push dword %1
 jmp isr_common
%endmacro
%macro ISR_ERR 1
global isr%1
isr%1: push dword %1
 jmp isr_common
%endmacro
ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR 8
ISR_NOERR 9
ISR_ERR 10
ISR_ERR 11
ISR_ERR 12
ISR_ERR 13
ISR_ERR 14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR 17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERR 29
ISR_ERR 30
ISR_NOERR 31
isr_common:
 cld
 pushad
 mov eax,[esp+32]
 mov edx,[esp+36]
 mov ecx,[esp+40]
 mov ebx,[esp+44]
 mov esi,[esp+48]
 push esp
 push esi
 push ebx
 push ecx
 push edx
 push eax
 call exception_handler
 add esp,24
 mov esp,eax
 popad
 ; scheduler_tick returns an IRQ-style saved frame when it switches tasks,
 ; but the original exception frame still has vector+error before IRET.
 ; C returns the selected task ESP; signal a switch by comparing it with the
 ; current exception register frame and skip vector/error only on no-switch.
 cmp eax,esp
 jne .resume_scheduled
 add esp,8
.resume_scheduled:
 iretd
irq0_stub:
 pushad
 cld
 push esp
 call irq0_handler
 add esp,4
 mov esp,eax
 popad
 iretd
irq1_stub:
 pushad
 cld
 call irq1_handler
 popad
 iretd

irq12_stub:
 pushad
 cld
 call irq12_handler
 popad
 iretd

syscall_stub:
 push ds
 push es
 push fs
 push gs
 pushad
 cld
 mov ax,0x10
 mov ds,ax
 mov es,ax
 mov fs,ax
 mov gs,ax
 mov eax,[esp+28]
 mov ebx,[esp+16]
 mov ecx,[esp+24]
 mov edi,[esp+0]
 mov edx,[esp+52]
 push edx
 push edi
 push ecx
 push ebx
 push eax
 call usermode_syscall_dispatch
 add esp,20
 ; pushad saved EAX is the last register slot, 28 bytes above ESP.
 ; Store the dispatcher result there so popad returns it to Ring 3 in EAX.
 mov [esp+28],eax
 popad
 pop gs
 pop fs
 pop es
 pop ds
 iretd


; Same saved-register layout as IRQ0, allowing the scheduler to resume either.
user_yield_stub:
 pushad
 cld
 push esp
 call user_yield_handler
 add esp,4
 mov esp,eax
 popad
 iretd
