; IO.inc - BIOS Screen & Keyboard Routines (NASM)

; Clears 80x25 screen and resets cursor to (0, 0)
clear_screen:
    push ax
    push bx
    push cx
    push dx
    mov ax, 0x0600              ; BIOS scroll up (AL=0 clears entire window)
    mov bh, 0x07                ; Light gray text on black background
    mov cx, 0x0000              ; Top-left (row 0, col 0)
    mov dx, 0x184F              ; Bottom-right (row 24, col 79)
    int 0x10
    mov ah, 0x02                ; Move cursor back to (0, 0)
    mov bh, 0
    mov dx, 0x0000
    int 0x10
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; Prints character in AL
print_char:
    push ax
    push bx
    mov ah, 0x0E
    mov bh, 0
    mov bl, 0x07
    int 0x10
    pop bx
    pop ax
    ret

; Prints carriage return + line feed
print_nl:
    push ax
    mov al, 0x0D
    call print_char
    mov al, 0x0A
    call print_char
    pop ax
    ret

; Prints NUL-terminated string at SI
print_str:
    push ax
    push si
ps_loop:
    mov al, [si]
    cmp al, 0
    je ps_done
    call print_char
    inc si
    jmp ps_loop
ps_done:
    pop si
    pop ax
    ret

; Prints unsigned 16-bit integer in AX
print_num:
    push ax
    push bx
    push cx
    push dx
    mov bx, 10
    xor cx, cx
pn_div:
    xor dx, dx                  ; Clear DX before 16-bit div (divides DX:AX by BX)
    div bx                      ; AX = quotient, DX = remainder (next digit)
    push dx                     ; Push digits (reverse order) so pop prints them forward
    inc cx
    cmp ax, 0
    jne pn_div
pn_out:
    pop dx
    add dl, '0'
    mov al, dl
    call print_char
    loop pn_out
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; Waits for a key and returns ASCII code in AL
read_key:
    mov ah, 0
    int 0x16
    ret

; Prints "Press any key..." and waits
wait_key:
    push ax
    push si
    mov si, s_press
    call print_str
    call read_key
    call print_nl
    pop si
    pop ax
    ret

; Reads up to 4 digits (with Backspace) and returns value in AX
read_num:
    push bx
    push cx
    push dx
    push di
    xor bx, bx
    xor di, di
rn_loop:
    mov ah, 0
    int 0x16
    cmp al, 0x0D                ; Enter
    je rn_done
    cmp al, 0x08                ; Backspace
    je rn_back
    cmp al, '0'
    jb rn_loop
    cmp al, '9'
    ja rn_loop
    cmp di, 4
    jae rn_loop
    call print_char
    mov cl, al
    sub cl, '0'
    xor ch, ch
    mov ax, bx
    mov dx, 10
    mul dx                      ; value = value * 10 + digit
    add ax, cx
    mov bx, ax
    inc di
    jmp rn_loop
rn_back:
    cmp di, 0
    je rn_loop
    dec di
    mov ax, bx
    xor dx, dx
    mov cx, 10
    div cx                      ; Drop last digit (value / 10)
    mov bx, ax
    mov al, 0x08                ; Erase on screen: back, space, back
    call print_char
    mov al, ' '
    call print_char
    mov al, 0x08
    call print_char
    jmp rn_loop
rn_done:
    call print_nl
    mov ax, bx
    pop di
    pop dx
    pop cx
    pop bx
    ret

; Reads up to CX characters into [DI] (with Backspace) and NUL-terminates
read_str:
    push ax
    push bx
    push di
    xor bx, bx
rs_loop:
    mov ah, 0
    int 0x16
    cmp al, 0x0D
    je rs_done
    cmp al, 0x08
    je rs_back
    cmp al, 0x20                ; Ignore non-printable control characters
    jb rs_loop
    cmp bx, cx
    jae rs_loop
    mov [bx+di], al
    inc bx
    call print_char
    jmp rs_loop
rs_back:
    cmp bx, 0
    je rs_loop
    dec bx
    mov al, 0x08
    call print_char
    mov al, ' '
    call print_char
    mov al, 0x08
    call print_char
    jmp rs_loop
rs_done:
    mov byte [bx+di], 0         ; NUL-terminate string
    call print_nl
    pop di
    pop bx
    pop ax
    ret

; Prints AX padded with trailing spaces to 6 columns
print_pad6:
    push ax
    push cx
    call print_num
    mov cx, 5
    cmp ax, 10
    jb pp_pad
    dec cx
    cmp ax, 100
    jb pp_pad
    dec cx
    cmp ax, 1000
    jb pp_pad
    dec cx
    cmp ax, 10000
    jb pp_pad
    dec cx
pp_pad:
    mov al, ' '
pp_sp:
    call print_char
    loop pp_sp
    pop cx
    pop ax
    ret