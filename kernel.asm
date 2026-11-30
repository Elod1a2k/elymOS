; kernel.asm - Stage 2 kernel (main program)
; Shows the main menu, calls the modules, and runs the Full Simulation.
#make_bin#
#LOAD_SEGMENT=0800#         ; these lines tell emu8086 where the kernel
#LOAD_OFFSET=0000#          ; loads and the starting register values
#CS=0800#
#IP=0000#
#DS=0800#
#ES=0800#
#SS=0800#
#SP=FFFE#

ORG 0000h

jmp start                   ; skip over the included code and data

include "data_OS.inc"       ; variables and messages
include "IO.inc"            ; screen/keyboard routines
include "process_FCFS.inc"  ; Process Management
include "memory_BF.inc"     ; Memory Management
include "file_CLD.inc"      ; File Management

; start: runs once. Fix the segment registers (boot loader left DS = 0)
start:
    cli                     ; interrupts off while changing SS/SP
    mov ax, cs
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0FFFEh
    sti

; main_loop: show the menu, read a key, go to that option
main_loop:
    call clear_screen
    lea si, s_title         ; LEA = load the text's address into SI
    call print_str          ; print_str prints the text at SI
    lea si, s_m1
    call print_str
    lea si, s_m2
    call print_str
    lea si, s_m3
    call print_str
    lea si, s_m4
    call print_str
    lea si, s_m0
    call print_str
    lea si, s_choice
    call print_str

    call read_key           ; key goes to AL
    call print_char         ; show the key
    call print_nl

    cmp al, '0'
    je do_exit              ; 0 = exit
    cmp al, '1'
    je go_proc              ; 1 = Process Management
    cmp al, '2'
    je go_mem               ; 2 = Memory Management
    cmp al, '3'
    je go_file              ; 3 = File Management
    cmp al, '4'
    je go_sim               ; 4 = Full Simulation

    lea si, s_bad           ; any other key
    call print_str
    call wait_key
    jmp main_loop

go_proc:
    call proc_menu
    jmp main_loop
go_mem:
    call mem_menu
    jmp main_loop
go_file:
    call file_menu
    jmp main_loop
go_sim:
    call sim_run
    jmp main_loop

; do_exit: no DOS to return to, so print a message and halt
do_exit:
    lea si, s_bye
    call print_str
halt_loop:
    hlt
    jmp halt_loop

; ------------------------------------------------------------
; sim_run: Full Simulation (FCFS + Best Fit working together)
; For each process, in arrival order:
;   1. free the memory of processes that already finished
;   2. try to load it into memory with Best Fit
;   3. if there is no room, wait until a running process finishes
;   4. then schedule it (FCFS) and compute its times
; Shows the loading log + memory map, then the Gantt chart + table.
; ------------------------------------------------------------
sim_run:
    push ax
    push bx
    push cx
    push si
    cmp p_cnt, 0
    ja sr_go
    lea si, s_none          ; no processes yet
    call print_str
    call wait_key
    jmp sr_end
sr_go:
    call clear_screen
    call proc_sort          ; FCFS order
    call mem_init           ; start with empty memory
    xor bx, bx
    mov cx, p_cnt
sr_clr:
    mov p_in[bx], 0         ; nobody is in memory yet
    add bx, 2
    loop sr_clr
    mov s_cpu, 0            ; CPU is free at time 0
    mov s_i, 0              ; start with the first process
    lea si, s_slog
    call print_str

sr_next:
    mov bx, s_i
    mov ax, p_at[bx]
    mov s_d, ax             ; try to enter memory at its arrival time
sr_retry:
    call sim_release        ; free memory of finished processes
    mov bx, s_i
    mov ax, p_pid[bx]       ; AX = process number
    mov bx, p_mem[bx]       ; BX = memory size
    call mem_alloc_bf       ; Best Fit (carry set = no room)
    jnc sr_loaded
    call sim_next_free      ; no room: wait for the next process to finish
    jmp sr_retry

sr_loaded:                  ; process is in memory, now schedule it (FCFS)
    mov bx, s_i
    mov ax, s_d
    cmp ax, s_cpu
    jae sr_st
    mov ax, s_cpu           ; start = later of (memory time, CPU free time)
sr_st:
    mov p_st[bx], ax        ; start time
    add ax, p_bt[bx]        ; finish = start + burst
    mov p_ft[bx], ax
    mov s_cpu, ax           ; CPU is free again at the finish time
    sub ax, p_at[bx]        ; turnaround = finish - arrival
    mov p_tat[bx], ax
    sub ax, p_bt[bx]        ; waiting = turnaround - burst
    mov p_wt[bx], ax
    mov p_in[bx], 1         ; it now holds memory
    mov al, 'P'             ; log line: "P1 loaded into memory at time 0"
    call print_char
    mov ax, p_pid[bx]
    call print_num
    lea si, s_sloaded
    call print_str
    mov ax, s_d
    call print_num
    call print_nl
    add s_i, 2              ; next process
    mov ax, s_i
    mov bx, p_cnt
    shl bx, 1
    cmp ax, bx
    jae sr_done             ; all processes handled
    jmp sr_next

sr_done:
    call print_nl
    lea si, s_smem
    call print_str
    call mem_show_map       ; memory after the last process was loaded
    call wait_key
    call clear_screen
    call proc_show_gantt    ; Gantt chart
    call print_nl
    call proc_show_table    ; table and averages
    call wait_key
sr_end:
    pop si
    pop cx
    pop bx
    pop ax
    ret

; sim_release: frees the memory of earlier processes whose
; finish time is at or before time s_d
sim_release:
    push ax
    push bx
    push cx
    mov cx, s_i
    shr cx, 1               ; CX = how many earlier processes
    jz srl_end              ; none
    xor bx, bx
srl_loop:
    cmp p_in[bx], 0
    je srl_next             ; not in memory
    mov ax, p_ft[bx]
    cmp ax, s_d
    ja srl_next             ; still running at time s_d
    mov ax, p_pid[bx]
    call mem_free           ; give its memory back
    mov p_in[bx], 0
srl_next:
    add bx, 2
    loop srl_loop
srl_end:
    pop cx
    pop bx
    pop ax
    ret

; sim_next_free: sets s_d to the earliest finish time among the
; earlier processes still in memory (the time room appears)
sim_next_free:
    push ax
    push bx
    push cx
    push dx
    mov cx, s_i
    shr cx, 1               ; CX = how many earlier processes
    jcxz snf_done
    mov dx, 0FFFFh          ; DX = smallest finish time so far
    xor bx, bx
snf_loop:
    cmp p_in[bx], 0
    je snf_next
    mov ax, p_ft[bx]
    cmp ax, dx
    jae snf_next
    mov dx, ax              ; new smallest
snf_next:
    add bx, 2
    loop snf_loop
    mov s_d, dx
snf_done:
    pop dx
    pop cx
    pop bx
    pop ax
    ret