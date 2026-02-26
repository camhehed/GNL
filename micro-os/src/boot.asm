[bits 16]
[org 0x7C00]

KERNEL_ADDR equ 0x1000
KERNEL_SECTORS equ 32
VBE_MODE equ 0x118

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    mov [boot_drive], dl

    mov ax, 0x4F01
    mov cx, VBE_MODE
    mov di, vbe_info
    int 0x10

    mov ax, [vbe_info + 40]
    mov [fb_addr], ax
    mov ax, [vbe_info + 42]
    mov [fb_addr + 2], ax

    mov ax, [vbe_info + 18]
    mov [fb_width], ax
    mov ax, [vbe_info + 20]
    mov [fb_height], ax
    mov ax, [vbe_info + 16]
    mov [fb_pitch], ax

    mov ax, 0x4F02
    mov bx, VBE_MODE
    or bx, 0x4000
    int 0x10

    mov ah, 0x02
    mov al, KERNEL_SECTORS
    mov ch, 0
    mov cl, 2
    mov dh, 0
    mov dl, [boot_drive]
    mov bx, KERNEL_ADDR
    int 0x13

    cli

    in al, 0x92
    or al, 2
    out 0x92, al

    lgdt [gdt_descriptor]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp 0x08:protected_mode

[bits 32]
protected_mode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000

    mov eax, [fb_addr]
    mov [KERNEL_ADDR - 16], eax
    mov ax, [fb_width]
    mov [KERNEL_ADDR - 12], ax
    mov ax, [fb_height]
    mov [KERNEL_ADDR - 10], ax
    mov ax, [fb_pitch]
    mov [KERNEL_ADDR - 8], ax

    jmp KERNEL_ADDR

boot_drive: db 0

fb_addr:   dd 0
fb_width:  dw 0
fb_height: dw 0
fb_pitch:  dw 0

gdt_start:
    dq 0

gdt_code:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10011010b
    db 11001111b
    db 0x00

gdt_data:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b
    db 11001111b
    db 0x00

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

vbe_info:
    times 256 db 0

times 510 - ($ - $$) db 0
dw 0xAA55
