.section .text
.global _start
.extern main
_start:
    mov 4(%esp), %eax
    mov 8(%esp), %edx
    push %edx
    push %eax
    call main
    add $8, %esp
    mov %eax, %ebx
    mov $0, %eax
    int $0x80
1:  jmp 1b
