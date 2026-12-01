; kernel.asm - Stage 2 Kernel (Root CMD Shell & C Sub-Shell Dispatcher)

[BITS 16]

extern _fcfs_shell
extern _mem_shell
extern _file_shell
extern _sim_run_cmd

segment _TEXT class=CODE public use16

..start:
start:
    cli
    mov ax, cs
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0xFFFE

    ; Zero out 32 KB of RAM after loaded kernel (0x0800:0x4600..0xC600) so BSS is clean on bare metal
    mov di, 0x4600
    mov cx, 0x8000
    xor al, al
    cld
    rep stosb

    sti

    call clear_screen
    mov si, s_banner
    call print_str

root_loop:
    mov si, s_prompt
    call print_str

    mov di, cmd_buf
    mov cx, 64
    call read_str

    call tokenize
    cmp word [argc], 0
    je root_loop

    mov si, [argv]
    mov di, k_fcfs
    call str_eq
    jc do_fcfs

    mov si, [argv]
    mov di, k_mem
    call str_eq
    jc do_mem

    mov si, [argv]
    mov di, k_file
    call str_eq
    jc do_file

    mov si, [argv]
    mov di, k_sim
    call str_eq
    jc do_sim

    mov si, [argv]
    mov di, k_help
    call str_eq
    jc do_help

    mov si, [argv]
    mov di, k_cls
    call str_eq
    jc do_cls

    mov si, [argv]
    mov di, k_exit
    call str_eq
    jc do_exit

    mov si, s_unk1
    call print_str
    mov si, [argv]
    call print_str
    mov si, s_unk2
    call print_str
    jmp root_loop

do_fcfs:
    call _fcfs_shell
    jmp root_loop

do_mem:
    call _mem_shell
    jmp root_loop

do_file:
    call _file_shell
    jmp root_loop

do_sim:
    call _sim_run_cmd
    jmp root_loop

do_help:
    mov si, s_help
    call print_str
    jmp root_loop

do_cls:
    call clear_screen
    jmp root_loop

do_exit:
    mov si, s_bye
    call print_str
halt_loop:
    hlt
    jmp halt_loop

; Splits cmd_buf on spaces/tabs into NUL-terminated tokens in argv[]
tokenize:
    push ax
    push bx
    push si
    mov word [argc], 0
    mov si, cmd_buf
    xor bx, bx
tok_skip:
    mov al, [si]
    cmp al, 0
    je tok_done
    cmp al, ' '
    je tok_ws
    cmp al, 9
    je tok_ws
    cmp word [argc], 4
    jae tok_done
    mov [argv + bx], si
    add bx, 2
    inc word [argc]
tok_word:
    mov al, [si]
    cmp al, 0
    je tok_done
    cmp al, ' '
    je tok_ws
    cmp al, 9
    je tok_ws
    inc si
    jmp tok_word
tok_ws:
    mov byte [si], 0
    inc si
    jmp tok_skip
tok_done:
    pop si
    pop bx
    pop ax
    ret

; Compares strings at SI and DI -> CF=1 if equal, CF=0 if different
str_eq:
    push ax
    push si
    push di
se_loop:
    mov al, [si]
    cmp al, [di]
    jne se_no
    cmp al, 0
    je se_yes
    inc si
    inc di
    jmp se_loop
se_yes:
    stc
    jmp se_end
se_no:
    clc
se_end:
    pop di
    pop si
    pop ax
    ret

%include "IO.inc"
%include "c_bridge.inc"

segment _DATA class=DATA public use16
segment CONST class=DATA public use16
segment CONST2 class=DATA public use16
segment _BSS class=BSS public use16
group DGROUP _TEXT _DATA CONST CONST2 _BSS

segment _DATA class=DATA public use16

s_banner    db 'elymOS Command Prompt [Version 1.0]', 13, 10
            db "Type 'help' for modules and commands.", 13, 10, 13, 10, 0
s_prompt    db 'elymOS> ', 0
s_bye       db 'Exiting elymOS...', 13, 10, 0
s_unk1      db "'", 0
s_unk2      db "' is not recognized. Type 'help' for commands.", 13, 10, 0

s_help      db 'Modules:', 13, 10
            db '  fcfs    Open Process Management (elymOS\FCFS>)', 13, 10
            db '  mem     Open Memory Management  (elymOS\MEM>)', 13, 10
            db '  file    Open File Management    (elymOS\FILE>)', 13, 10
            db 'Commands:', 13, 10
            db '  sim     Run Full Simulation (FCFS + Best Fit)', 13, 10
            db '  cls     Clear screen', 13, 10
            db '  exit    Shut down elymOS', 13, 10, 0

k_fcfs      db 'fcfs', 0
k_mem       db 'mem', 0
k_file      db 'file', 0
k_sim       db 'sim', 0
k_help      db 'help', 0
k_cls       db 'cls', 0
k_exit      db 'exit', 0

s_press     db 'Press any key...', 0

cmd_buf     times 66 db 0
argc        dw 0
argv        times 4 dw 0