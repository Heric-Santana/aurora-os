BITS 32
section .text
global usermode_enter
global usermode_probe
extern usermode_returned
usermode_enter:
    mov eax,[esp+4]
    mov edx,[esp+8]
    cli
    mov ax,0x23
    mov ds,ax
    mov es,ax
    mov fs,ax
    mov gs,ax
    push dword 0x23
    push edx
    pushfd
    pop ecx
    or ecx,0x200
    push ecx
    push dword 0x1B
    push eax
    iretd
usermode_probe:
    mov eax,0x41555233
    int 0x80
.hang:
    jmp .hang
