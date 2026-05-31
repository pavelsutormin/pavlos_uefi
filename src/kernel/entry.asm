[bits 64]
global _start
extern kernel_main

_start:
    ; The bootloader passed the BootInfo pointer in the RDI register.
    ; System V ABI requires the stack to be 16-byte aligned before a function call.
    ; Since the bootloader's 'call' pushed an 8-byte return address, we align it.
    push rbp
    mov rbp, rsp
    and rsp, -16
    call kernel_main
.halt:
    cli
    hlt
    jmp .halt
