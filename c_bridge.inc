; c_bridge.inc - 16-bit cdecl wrappers so C can call IO.inc
; cdecl passes args on stack at [bp+4], [bp+6], returns in AX, and preserves SI/DI.

global _c_clear_screen
global _c_print_char
global _c_print_nl
global _c_print_str
global _c_print_num
global _c_print_pad6
global _c_read_key
global _c_wait_key
global _c_read_num
global _c_read_str

_c_clear_screen:
    call clear_screen
    ret

_c_print_char:
    push bp
    mov bp, sp                  ; Stack frame: [bp+2]=return addr, [bp+4]=1st arg
    mov al, [bp+4]
    call print_char
    pop bp
    ret

_c_print_nl:
    call print_nl
    ret

_c_print_str:
    push bp
    mov bp, sp
    push si                     ; cdecl requires preserving SI
    mov si, [bp+4]
    call print_str
    pop si
    pop bp
    ret

_c_print_num:
    push bp
    mov bp, sp
    mov ax, [bp+4]
    call print_num
    pop bp
    ret

_c_print_pad6:
    push bp
    mov bp, sp
    mov ax, [bp+4]
    call print_pad6
    pop bp
    ret

_c_read_key:
    call read_key
    xor ah, ah                  ; Zero high byte for 16-bit return
    ret

_c_wait_key:
    call wait_key
    ret

_c_read_num:
    call read_num
    ret

_c_read_str:
    push bp
    mov bp, sp
    push di                     ; cdecl requires preserving DI
    mov di, [bp+4]              ; 1st arg: char *buf
    mov cx, [bp+6]              ; 2nd arg: max_len
    call read_str
    pop di
    pop bp
    ret