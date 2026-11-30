; file_CLD.inc - File Management (Create, List, Delete)
; Each file has a name (max 8 characters), a size in KB, and a
; "used" flag. Files live in a table of 8 slots.
; f_used/f_size are words (row * 2), f_name uses 16 bytes per row.

; file_ask_name: asks for a file name, stores it in f_tmp
; (asks again if the name is empty)
file_ask_name:
    push cx
    push di
    push si
fan_again:
    lea si, s_fname
    call print_str
    lea di, f_tmp           ; DI = where to store the name
    mov cx, 8               ; max 8 characters
    call read_str
    cmp f_tmp, 0            ; first character is the end marker = empty
    je fan_again
    pop si
    pop di
    pop cx
    ret

; file_find: looks for the name in f_tmp among the used files
; Out: carry clear = found, SI = row offset (row * 2)
;      carry set   = not found
file_find:
    push ax
    push bx
    push cx
    push di
    xor si, si              ; SI = row offset
    mov cx, MAXF
ff_row:
    cmp f_used[si], 0
    je ff_next              ; empty slot, skip
    mov bx, si
    shl bx, 1
    shl bx, 1
    shl bx, 1               ; BX = row * 16
    lea di, f_name
    add di, bx              ; DI = the stored name
    xor bx, bx              ; BX = character number
ff_cmp:
    mov al, f_tmp[bx]       ; typed character
    cmp al, [bx+di]         ; compare with the stored character
    jne ff_next             ; different, try the next file
    cmp al, 0               ; both ended together = same name
    je ff_found
    inc bx
    jmp ff_cmp
ff_next:
    add si, 2
    loop ff_row
    stc                     ; not found
    jmp ff_end
ff_found:
    clc                     ; found
ff_end:
    pop di
    pop cx
    pop bx
    pop ax
    ret

; file_create: asks for a name and size, then adds the file
file_create:
    push ax
    push bx
    push cx
    push si
    push di
    call file_ask_name
    call file_find
    jnc fc_exists           ; found = the name is already taken
    xor si, si
    mov cx, MAXF
fc_slot:
    cmp f_used[si], 0
    je fc_free              ; found an empty slot
    add si, 2
    loop fc_slot
    lea si, s_ffull         ; no empty slot
    call print_str
    jmp fc_end
fc_free:
    mov f_row, si           ; remember the slot (SI is needed for text)
fc_size:
    lea si, s_fsize
    call print_str
    call read_num
    cmp ax, 1
    jb fc_size              ; size must be 1 or more
    mov si, f_row
    mov f_size[si], ax      ; store the size
    mov f_used[si], 1       ; slot is now used
    mov bx, si
    shl bx, 1
    shl bx, 1
    shl bx, 1               ; BX = row * 16
    lea di, f_name
    add di, bx              ; DI = where to store the name
    xor bx, bx
fc_copy:
    mov al, f_tmp[bx]       ; copy the name, including the end marker
    mov [bx+di], al
    inc bx
    cmp al, 0
    jne fc_copy
    lea si, s_fcreated
    call print_str
    jmp fc_end
fc_exists:
    lea si, s_fexists
    call print_str
fc_end:
    call wait_key
    pop di
    pop si
    pop cx
    pop bx
    pop ax
    ret

; file_list: shows all files (name and size)
file_list:
    push ax
    push bx
    push cx
    push dx
    push si
    lea si, s_flhead
    call print_str
    mov f_n, 0              ; files shown so far
    xor bx, bx              ; BX = row offset
    mov cx, MAXF
fl_row:
    cmp f_used[bx], 0
    je fl_next              ; empty slot, skip
    inc f_n
    push bx                 ; save the row offset
    shl bx, 1
    shl bx, 1
    shl bx, 1               ; BX = row * 16
    lea si, f_name
    add si, bx              ; SI = the name
    xor dx, dx              ; DX = name length
fl_ch:
    mov al, [si]
    cmp al, 0               ; end of name?
    je fl_pad
    call print_char
    inc si
    inc dx
    jmp fl_ch
fl_pad:
    push cx
    mov cx, 10
    sub cx, dx              ; spaces needed to reach 10 columns
    mov al, ' '
fl_sp:
    call print_char
    loop fl_sp
    pop cx
    pop bx                  ; get the row offset back
    mov ax, f_size[bx]
    call print_num          ; print the size
    call print_nl
fl_next:
    add bx, 2
    loop fl_row
    cmp f_n, 0
    jne fl_end
    lea si, s_fnone         ; no files at all
    call print_str
fl_end:
    call wait_key
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

; file_delete: asks for a name, then removes that file
file_delete:
    push ax
    push si
    call file_ask_name
    call file_find
    jc fd_none              ; not found
    mov f_used[si], 0       ; free the slot
    mov f_size[si], 0
    lea si, s_fdeleted
    call print_str
    jmp fd_end
fd_none:
    lea si, s_fnofile
    call print_str
fd_end:
    call wait_key
    pop si
    pop ax
    ret

; file_menu: File Management menu (called from the main menu)
file_menu:
    push ax
    push si
fm_loop:
    call clear_screen
    lea si, s_ftitle
    call print_str
    lea si, s_fm1
    call print_str
    lea si, s_fm2
    call print_str
    lea si, s_fm3
    call print_str
    lea si, s_fm0
    call print_str
    lea si, s_choice
    call print_str

    call read_key
    call print_char
    call print_nl

    cmp al, '1'
    je fm_create
    cmp al, '2'
    je fm_list
    cmp al, '3'
    je fm_delete
    cmp al, '0'
    je fm_back
    lea si, s_bad           ; any other key
    call print_str
    call wait_key
    jmp fm_loop
fm_create:
    call file_create
    jmp fm_loop
fm_list:
    call clear_screen
    call file_list
    jmp fm_loop
fm_delete:
    call file_delete
    jmp fm_loop
fm_back:
    pop si
    pop ax
    ret                     ; back to the main menu