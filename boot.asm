
#make_boot#

org 7c00h 

    mov ax, 07C0h
    mov ss, ax
    mov sp, 03FEh
    
    xor ax, ax
    mov ds, ax
    mov boot_drv, dl
    
    mov ax, 0003h
    int 10h
    
    lea si, s_load
    call print_string
    
    
    mov ah, 02h
    mov al, 17
    mov ch, 0
    mov cl, 2
    mov dh, 0
    mov dl, boot_drv
    mov bx, 0800h
    mov es, bx
    mov bx, 0
    int 13h
    jc load_fail
    
    jmp 0800h:0000h
    
    
load_fail:
    lea si, s_err
    call print_string
    mov ah, 0
    int 16h
    
hang:
    jmp hang
    
print_string:
    mov ah, 0Eh
    mov bh, 0
    
ps_next:
    mov al, [si]
    cmp al, 0
    je ps_end
    int 10h
    inc si
    jmp ps_next
    
ps_end:
    ret
     

boot_drv    db 0
s_load      db 'Loading elymOS...' 13, 10, 0
s_err       db 'Disk read error!', 13, 10, 0