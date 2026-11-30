; boot.asm - Stage 1 Bootloader (loads kernel.bin to 0x0800:0x0000)

[BITS 16]
[ORG 0x7C00]                    ; BIOS always loads the boot sector at 0x7C00

    mov ax, 0x07C0              ; Place temporary stack right below 0x7C00+0x03FE
    mov ss, ax
    mov sp, 0x03FE

    xor ax, ax
    mov ds, ax                  ; DS=0 so label addresses match [ORG 0x7C00]
    mov [boot_drv], dl          ; BIOS passes the boot drive ID in DL (0x00=FDD, 0x80=HDD/USB)

    mov ax, 0x0003              ; AH=0x00, AL=0x03 -> 80x25 text mode (also clears screen)
    int 0x10

    mov si, s_load
    call print_string

    ; BIOS int 0x13 (AH=2): read 17 sectors from CHS (0,0,2) into ES:BX (0x0800:0x0000)
    mov ah, 0x02
    mov al, 17
    mov ch, 0
    mov cl, 2                   ; Sector 1 is this bootloader; kernel starts at sector 2
    mov dh, 0
    mov dl, [boot_drv]
    mov bx, 0x0800
    mov es, bx
    xor bx, bx
    int 0x13
    jc load_fail                ; Carry flag set = disk read error

    jmp 0x0800:0x0000           ; Far jump sets CS=0x0800, IP=0x0000

; Prints disk error, waits for a key, and halts
load_fail:
    mov si, s_err
    call print_string
    mov ah, 0
    int 0x16

hang:
    hlt                         ; Sleep CPU until next interrupt
    jmp hang

; Prints NUL-terminated string at SI
print_string:
    mov ah, 0x0E                ; BIOS teletype output
    mov bh, 0

ps_next:
    mov al, [si]
    cmp al, 0
    je ps_end
    int 0x10
    inc si
    jmp ps_next

ps_end:
    ret

boot_drv    db 0
s_load      db 'Loading elymOS...', 13, 10, 0
s_err       db 'Disk read error!', 13, 10, 0

times 510 - ($ - $$) db 0       ; Fill remaining bytes up to 510 ($ = here, $$ = start)
dw 0xAA55                       ; Required BIOS/Rufus boot signature at bytes 510-511