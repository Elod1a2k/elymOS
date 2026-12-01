; boot.asm - Stage 1 Bootloader (BPB-safe, LBA + multi-track CHS fallback)

[BITS 16]
[ORG 0x7C00]

    jmp short boot_start
    nop

; Dummy FAT12 BPB so real USB BIOSes do not overwrite code at 0x7C03..0x7C3D
    db 'ELYMOS  '               ; OEM Name (8 bytes)
    dw 512                      ; Bytes per sector
    db 1                        ; Sectors per cluster
    dw 1                        ; Reserved sectors
    db 2                        ; Number of FATs
    dw 224                      ; Root directory entries
    dw 2880                     ; Total sectors (1.44 MB)
    db 0xF0                     ; Media descriptor
    dw 9                        ; Sectors per FAT
    dw 18                       ; Sectors per track
    dw 2                        ; Number of heads
    dd 0                        ; Hidden sectors
    dd 0                        ; Large total sectors
    db 0                        ; Drive number
    db 0                        ; Reserved
    db 0x29                     ; Extended boot signature
    dd 0x12345678               ; Volume serial number
    db 'ELYMOS     '            ; Volume label (11 bytes)
    db 'FAT12   '               ; File system type (8 bytes)

boot_start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00              ; Stack grows down below 0x7C00
    sti
    mov [boot_drv], dl          ; Save BIOS boot drive ID

    mov ax, 0x0003              ; Clear screen (80x25 text mode)
    int 0x10

    mov si, s_load
    call print_string

    ; 1. Try BIOS LBA Extended Read (AH=0x42) first (best for USB drives)
    mov ah, 0x42
    mov dl, [boot_drv]
    mov si, dap
    int 0x13
    jnc boot_kernel             ; Success -> jump to kernel

    ; 2. Fallback: reset drive and use CHS read across Head 0 and Head 1
    xor ah, ah
    mov dl, [boot_drv]
    int 0x13

    ; Read first 17 sectors from Track 0, Head 0, Sector 2 -> 0x0800:0x0000
    mov ah, 0x02
    mov al, 17
    mov ch, 0
    mov cl, 2
    mov dh, 0
    mov dl, [boot_drv]
    mov bx, 0x0800
    mov es, bx
    xor bx, bx                  ; Offset 0x0000
    int 0x13
    jc load_fail

    ; Read next 18 sectors from Track 0, Head 1, Sector 1 -> 0x0800:0x2200 (17*512)
    mov ah, 0x02
    mov al, 18
    mov ch, 0
    mov cl, 1
    mov dh, 1
    mov dl, [boot_drv]
    mov bx, 0x0800
    mov es, bx
    mov bx, 0x2200
    int 0x13
    jc load_fail

boot_kernel:
    jmp 0x0800:0x0000           ; Jump to Stage 2 kernel at offset 0x0000

load_fail:
    mov si, s_err
    call print_string
    mov ah, 0
    int 0x16
hang:
    hlt
    jmp hang

print_string:
    mov ah, 0x0E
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

; Disk Address Packet for BIOS LBA read (reads 35 sectors from LBA 1 to 0x0800:0x0000)
align 4
dap:
    db 0x10                     ; Packet size (16 bytes)
    db 0                        ; Reserved
    dw 35                       ; Sectors to read (17,920 bytes)
    dw 0x0000                   ; Destination offset (0x0000!)
    dw 0x0800                   ; Destination segment
    dq 1                        ; Starting LBA sector (sector 0 = bootloader)

boot_drv    db 0
s_load      db 'Loading elymOS...', 13, 10, 0
s_err       db 'Disk read error!', 13, 10, 0

times 510 - ($ - $$) db 0
dw 0xAA55