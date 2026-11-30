clear_screen:
    push ax
    push bx
    push cx
    push dx
    mov ax, 0600h           ; scroll window up, AL=0 = clear all
    mov bh, 07h             ; color: light gray on black
    mov cx, 0000h           ; top-left corner
    mov dx, 184Fh           ; bottom-right corner
    int 10h
    mov ah, 02h             ; move cursor
    mov bh, 0
    mov dx, 0000h           ; row 0, column 0
    int 10h
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; print_char: prints the character in AL
print_char:
    push ax
    push bx
    mov ah, 0Eh             ; BIOS: print character
    mov bh, 0
    mov bl, 07h
    int 10h
    pop bx
    pop ax
    ret

; print_nl: moves to the next line
print_nl:
    push ax
    mov al, 0Dh             ; carriage return (start of line)
    call print_char
    mov al, 0Ah             ; line feed (down one line)
    call print_char
    pop ax
    ret

; print_str: prints the zero-ended text at SI
print_str:
    push ax
    push si
ps_loop:
    mov al, [si]            ; next character
    cmp al, 0               ; end of text?
    je ps_done
    call print_char
    inc si
    jmp ps_loop
ps_done:
    pop si
    pop ax
    ret

; print_num: prints the number in AX (0-65535)
; Divide by 10 to get the digits from last to first, push them,
; then pop them to print in the right order. Example: 123 -> 3,2,1 -> "123"
print_num:
    push ax
    push bx
    push cx
    push dx
    mov bx, 10
    xor cx, cx              ; CX = digit count
pn_div:
    xor dx, dx              ; DX must be 0 before dividing
    div bx                  ; AX = AX / 10, DX = last digit
    push dx                 ; save the digit
    inc cx
    cmp ax, 0
    jne pn_div              ; repeat until nothing is left
pn_out:
    pop dx                  ; digits come out in the right order
    add dl, '0'             ; number -> character
    mov al, dl
    call print_char
    loop pn_out
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; read_key: waits for a key, returns it in AL (not shown on screen)
read_key:
    mov ah, 0
    int 16h
    ret

; wait_key: prints "Press any key..." and waits
wait_key:
    push ax
    push si
    lea si, s_press
    call print_str
    call read_key
    call print_nl
    pop si
    pop ax
    ret

; read_num: user types a number (max 4 digits) and presses Enter
; Returns the number in AX. Backspace works, other keys are ignored.
; Each digit does: value = value * 10 + digit  (1 -> 12 -> 123)
read_num:
    push bx
    push cx
    push dx
    push di
    xor bx, bx              ; BX = value so far
    xor di, di              ; DI = digits typed
rn_loop:
    mov ah, 0
    int 16h                 ; key goes to AL
    cmp al, 0Dh             ; Enter?
    je rn_done
    cmp al, 08h             ; Backspace?
    je rn_back
    cmp al, '0'
    jb rn_loop              ; not a digit, ignore
    cmp al, '9'
    ja rn_loop
    cmp di, 4
    jae rn_loop             ; already 4 digits, ignore
    call print_char         ; show the digit
    mov cl, al
    sub cl, '0'             ; character -> number
    xor ch, ch              ; CX = digit
    mov ax, bx
    mov dx, 10
    mul dx                  ; value * 10
    add ax, cx              ; + digit
    mov bx, ax
    inc di
    jmp rn_loop
rn_back:
    cmp di, 0
    je rn_loop              ; nothing to erase
    dec di
    mov ax, bx
    xor dx, dx
    mov cx, 10
    div cx                  ; value / 10 drops the last digit
    mov bx, ax
    mov al, 08h
    call print_char         ; cursor back
    mov al, ' '
    call print_char         ; erase the digit
    mov al, 08h
    call print_char         ; cursor back again
    jmp rn_loop
rn_done:
    call print_nl
    mov ax, bx              ; return value in AX
    pop di
    pop dx
    pop cx
    pop bx
    ret

; read_str: user types text and presses Enter
; In: DI = buffer address, CX = max characters
; The text is stored with a zero at the end. Backspace works.
read_str:
    push ax
    push bx
    push di
    xor bx, bx              ; BX = characters typed
rs_loop:
    mov ah, 0
    int 16h
    cmp al, 0Dh             ; Enter?
    je rs_done
    cmp al, 08h             ; Backspace?
    je rs_back
    cmp al, 20h
    jb rs_loop              ; control key, ignore
    cmp bx, cx
    jae rs_loop             ; buffer full, ignore
    mov [bx+di], al         ; store the character
    inc bx
    call print_char
    jmp rs_loop
rs_back:
    cmp bx, 0
    je rs_loop              ; nothing to erase
    dec bx
    mov al, 08h
    call print_char
    mov al, ' '
    call print_char         ; erase on screen
    mov al, 08h
    call print_char
    jmp rs_loop
rs_done:
    mov byte ptr [bx+di], 0 ; end of text
    call print_nl
    pop di
    pop bx
    pop ax
    ret

; print_pad6: prints AX, then spaces so it takes 6 characters
; (keeps table columns lined up)
print_pad6:
    push ax
    push cx
    call print_num
    mov cx, 5               ; 1 digit  -> 5 spaces
    cmp ax, 10
    jb pp_pad
    dec cx                  ; 2 digits -> 4 spaces
    cmp ax, 100
    jb pp_pad
    dec cx                  ; 3 digits -> 3 spaces
    cmp ax, 1000
    jb pp_pad
    dec cx                  ; 4 digits -> 2 spaces
    cmp ax, 10000
    jb pp_pad
    dec cx                  ; 5 digits -> 1 space
pp_pad:
    mov al, ' '
pp_sp:
    call print_char
    loop pp_sp
    pop cx
    pop ax
    ret