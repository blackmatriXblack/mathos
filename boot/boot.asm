; boot.asm - Multiboot header, entry point, and stack setup
; Produced as COFF object for linking with C code

[BITS 32]

section .multiboot align=4
align 4
    dd 0x1BADB002              ; magic
    dd 0x00000003              ; flags: page align + memory map (ELF load addr)
    dd -(0x1BADB002 + 0x00000003) ; checksum

section .text
global _start
extern _kernel_main

_start:
    mov esp, stack_top
    push ebx                    ; multiboot info structure
    push eax                    ; multiboot magic
    call _kernel_main
    
.halt:
    cli
    hlt
    jmp .halt

section .bss
align 16
stack_bottom:
    resb 32768                  ; 32KB stack
stack_top:
