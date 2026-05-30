; floppy_boot.asm - Floppy boot sector for MATH OS
; Loads kernel from sectors 1+ on the floppy to address 0x100000
; Assembled with NASM: nasm floppy_boot.asm -f bin -o floppy_boot.bin

[BITS 16]
[ORG 0x7C00]

; BPB
jmp short start
nop

bpb_oem:            db "MATHOS  "
bpb_bytes_per_sec:  dw 512
bpb_sec_per_cluster:db 1
bpb_reserved_sec:   dw 1
bpb_num_fats:       db 2
bpb_root_entries:   dw 224
bpb_total_sectors:  dw 2880
bpb_media_desc:     db 0xF0
bpb_fat_size:       dw 9
bpb_sec_per_track:  dw 18
bpb_num_heads:      dw 2
bpb_hidden_sec:     dd 0
bpb_total_sec32:    dd 0
bs_drive_num:       db 0
bs_reserved:        db 0
bs_boot_sig:        db 0x29
bs_vol_id:          dd 0x20260529
bs_vol_label:       db "MATH OS    "
bs_fs_type:         db "FAT12   "

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    mov [bs_drive_num], dl

    ; Display boot message
    mov si, msg_boot
    call print_str

    ; Read 128 sectors (65536 bytes) from the floppy starting at sector 1
    ; This gives us plenty of room for the kernel (max 64KB)
    mov ax, 0x1000        ; ES = 0x1000
    mov es, ax
    xor bx, bx            ; BX = 0x0000 (load addr: 0x10000)

    mov ah, 0x02          ; int 13h, ah=2 (read sectors)
    mov al, 128           ; Read 128 sectors (64KB)
    mov ch, 0             ; Cylinder 0
    mov cl, 2             ; Sector 2 (sector 1 = boot sector, 0-indexed)
    mov dh, 0             ; Head 0
    mov dl, [bs_drive_num]
    int 0x13
    jc .disk_error

    ; Check if we read enough (will need to check actual kernel size)

    ; Enable A20 gate
    in al, 0x92
    or al, 2
    out 0x92, al

    ; Load GDT
    lgdt [gdtr]

    ; Switch to protected mode
    mov eax, cr0
    or al, 1
    mov cr0, eax

    jmp dword 0x08:pmode_start

.disk_error:
    mov si, msg_error
    call print_str
.hang:
    cli
    hlt
    jmp .hang

print_str:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp print_str
.done:
    ret

[BITS 32]
pmode_start:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x7C00

    ; Copy kernel from 0x10000 to 0x100000 (copy 65536 bytes)
    cld
    mov esi, 0x10000
    mov edi, 0x100000
    mov ecx, 65536           ; Copy 64KB (max kernel size)
    rep movsb

    ; Jump to kernel entry point (_start at 0x101000)
    jmp 0x101000

; GDT
align 8
gdt:
    dq 0x0000000000000000   ; Null
    dq 0x00CF9A000000FFFF   ; Code ring 0, 32-bit, 4GB
    dq 0x00CF92000000FFFF   ; Data ring 0, 32-bit, 4GB
gdt_end:

gdtr:
    dw gdt_end - gdt - 1
    dd gdt

msg_boot:  db "MATH OS", 0x0D, 0x0A, 0
msg_error: db "Boot Error!", 0

times 510 - ($ - $$) db 0
dw 0xAA55
