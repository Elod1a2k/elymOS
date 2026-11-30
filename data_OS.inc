; data_OS.inc - all variables and messages
; db = byte or text, dw = word (2 bytes), equ = constant
; 13,10 = new line, 0 = end of text, 5 dup(0) = five zeros

; ---------- main menu ----------
s_title  db '===== elymOS Simulator =====', 13, 10, 0
s_m1     db '[1] Process Management (FCFS)', 13, 10, 0
s_m2     db '[2] Memory Management (Best Fit)', 13, 10, 0
s_m3     db '[3] File Management', 13, 10, 0
s_m4     db '[4] Run Full Simulation', 13, 10, 0
s_m0     db '[0] Exit', 13, 10, 0
s_choice db 'Choice: ', 0

; ---------- common messages ----------
s_bad    db 'Invalid choice. Try again.', 13, 10, 0
s_bye    db 'Exiting elymOS  Simulator...', 13, 10, 0
s_press  db 'Press any key...', 0

; ---------- process management ----------
MAXP     equ 5                  ; max number of processes
p_cnt    dw 0                   ; processes added so far

; Process table: one array per field, one item per process.
; Items are words (2 bytes), so row N is at byte offset N*2.
p_pid    dw 5 dup(0)            ; process number
p_at     dw 5 dup(0)            ; arrival time
p_bt     dw 5 dup(0)            ; burst time
p_mem    dw 5 dup(0)            ; memory size in KB
p_st     dw 5 dup(0)            ; start time
p_ft     dw 5 dup(0)            ; finish time
p_wt     dw 5 dup(0)            ; waiting time
p_tat    dw 5 dup(0)            ; turnaround time
p_in     dw 5 dup(0)            ; 1 = process is in memory (Full Simulation)

sum_wt   dw 0                   ; total waiting time (for the average)
sum_tat  dw 0                   ; total turnaround time (for the average)

s_ptitle db '-- Process Management (FCFS) --', 13, 10, 0
s_pcount db 'Processes added: ', 0
s_pm1    db '[1] Add process', 13, 10, 0
s_pm2    db '[2] Run FCFS and show results', 13, 10, 0
s_pm3    db '[3] Clear all processes', 13, 10, 0
s_pm0    db '[0] Back', 13, 10, 0
s_full   db 'Process list is full (max 5).', 13, 10, 0
s_addp   db 'Adding process P', 0
s_arr    db 'Arrival time (0-99): ', 0
s_bur    db 'Burst time (1-99): ', 0
s_msz    db 'Memory size in KB (1-999): ', 0
s_added  db 'Process added.', 13, 10, 0
s_none   db 'No processes yet. Add one first.', 13, 10, 0
s_cleared db 'All processes cleared.', 13, 10, 0
s_gantt  db 'Gantt chart (FCFS):', 13, 10, 0
s_cella  db '| P', 0                       ; start of a Gantt cell
s_cellb  db '  ', 0                        ; end of a Gantt cell
s_idle   db '|Idle ', 0                    ; CPU waiting
s_thead  db 'PID    AT    BT    ST    FT    WT    TAT', 13, 10, 0
s_avgwt  db 'Avg WT  = ', 0
s_avgtat db 'Avg TAT = ', 0

; ---------- memory management ----------
MAXB     equ 10                 ; max number of memory blocks
TOTMEM   equ 1000               ; total memory in KB
m_cnt    dw 1                   ; number of blocks (starts as 1 big free block)

; Block table, kept in address order. Owner 0 = free block.
m_start  dw 10 dup(0)           ; where the block starts (KB)
m_size   dw 1000, 9 dup(0)      ; block size (KB), block 0 = all memory
m_owner  dw 10 dup(0)           ; process number, or 0 if free
t_pid    dw 0                   ; process being allocated
t_req    dw 0                   ; size being requested

s_mtitle db '-- Memory Management (Best Fit) --', 13, 10, 0
s_mm1    db '[1] Allocate memory', 13, 10, 0
s_mm2    db '[2] Free memory', 13, 10, 0
s_mm3    db '[3] Show memory map', 13, 10, 0
s_mm4    db '[4] Reset memory', 13, 10, 0
s_mm0    db '[0] Back', 13, 10, 0
s_mpid   db 'Process number (1-99): ', 0
s_malloc db 'Memory allocated.', 13, 10, 0
s_mfail  db 'Not enough memory.', 13, 10, 0
s_mfreed db 'Memory freed.', 13, 10, 0
s_mnone  db 'No memory held by that process.', 13, 10, 0
s_mreset db 'Memory reset.', 13, 10, 0
s_mmap   db 'Memory map (total 1000 KB):', 13, 10, 0
s_mhead  db 'START SIZE  OWNER', 13, 10, 0
s_free   db 'Free', 0

; ---------- file management ----------
MAXF     equ 8                  ; max number of files
f_used   dw 8 dup(0)            ; 1 = slot in use
f_size   dw 8 dup(0)            ; file size in KB
f_name   db 128 dup(0)          ; names, 16 bytes per file (8 characters + 0)
f_tmp    db 9 dup(0)            ; the name the user just typed
f_row    dw 0                   ; temporary: row offset
f_n      dw 0                   ; temporary: files counted

s_ftitle db '-- File Management --', 13, 10, 0
s_fm1    db '[1] Create file', 13, 10, 0
s_fm2    db '[2] List files', 13, 10, 0
s_fm3    db '[3] Delete file', 13, 10, 0
s_fm0    db '[0] Back', 13, 10, 0
s_fname  db 'File name (max 8 characters): ', 0
s_fsize  db 'File size in KB (1-9999): ', 0
s_fcreated db 'File created.', 13, 10, 0
s_fexists db 'A file with that name already exists.', 13, 10, 0
s_ffull  db 'File list is full (max 8).', 13, 10, 0
s_flhead db 'NAME      SIZE (KB)', 13, 10, 0
s_fnone  db 'No files yet.', 13, 10, 0
s_fdeleted db 'File deleted.', 13, 10, 0
s_fnofile db 'File not found.', 13, 10, 0

; ---------- full simulation ----------
s_i      dw 0                   ; offset of the process being loaded
s_d      dw 0                   ; time the process is trying to enter memory
s_cpu    dw 0                   ; time the CPU becomes free
s_slog   db 'Memory loading log:', 13, 10, 0
s_sloaded db ' loaded into memory at time ', 0
s_smem   db 'Memory after the last process was loaded:', 13, 10, 0