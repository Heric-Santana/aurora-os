BITS 32

section .text
global irq1_stub
extern irq1_handler

irq1_stub:
    pushad
    cld
    call irq1_handler
    popad
    iretd
