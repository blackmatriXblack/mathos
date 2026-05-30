; cdboot.asm - No-emulation CD bootloader for MATH OS
; Loads kernel at 0x100000 and jumps to it
; Assembled with NASM: nasm cdboot.asm -f bin -o cdboot.bin

[ORG 0x7C00]
[BITS 16]

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    ; Save boot drive
    mov [boot_drive], dl

    ; Display boot message
    mov si, msg_boot
    call print_string

    ; Enable A20 gate
    in al, 0x92
    or al, 2
    out 0x92, al

    ; Load Global Descriptor Table
    lgdt [gdtr]

    ; Switch to protected mode
    mov eax, cr0
    or al, 1
    mov cr0, eax

    ; Far jump to flush prefetch and reload CS
    jmp dword 0x08:pmode

print_string:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp print_string
.done:
    ret

[BITS 32]
pmode:
    ; Set up segment registers for protected mode
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x7C00

    ; Copy kernel from after boot code to 0x100000
    ; Source: 0x7C00 + boot_code_size (right after this code)
    ; Destination: 0x100000
    cld
    mov esi, kernel_data
    mov edi, 0x100000
    mov ecx, kernel_len
    rep movsb

    mov si, msg_ok
    call print_string_pm

    ; Jump to kernel entry point
    jmp dword 0x08:0x100000

    ; Should never return
    cli
    hlt

print_string_pm:
    ; Simplistic VGA text mode output for debugging
    ; (Writes directly to 0xB8000 at current cursor position)
    pushad
    mov edi, 0xB8000
    xor eax, eax
    mov ax, [cursor_pos]
    shl eax, 1
    add edi, eax
.next:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    mov [edi], ax
    add edi, 2
    inc word [cursor_pos]
    jmp .next
.done:
    popad
    ret

section .data
align 4
boot_drive: db 0
cursor_pos: dw 0x0028    ; Row 1, Col ~40

msg_boot:  db "MATH OS Booting...", 0
msg_ok:    db "Jumping to kernel...", 0

; GDT
align 8
gdt:
    dq 0x0000000000000000   ; Null descriptor
    dq 0x00CF9A000000FFFF   ; Code: ring 0, 32-bit, 4GB limit, present, code, read
    dq 0x00CF92000000FFFF   ; Data: ring 0, 32-bit, 4GB limit, present, data, write
gdt_end:

gdtr:
    dw gdt_end - gdt - 1
    dd gdt

; Padding to align kernel data
times 512 - ($ - $$) db 0

; Kernel data starts here at offset 512
kernel_data:
; Kernel binary will be appended after this file is assembled
; kernel_len must be set correctly
kernel_len: dd 0

; Boot signature at the very start
; (Already covered by the ORG and padding above)
