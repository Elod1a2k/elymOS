; data_OS.inc - Shared OS variables and strings (NASM)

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
s_bye    db 'Exiting elymOS Simulator...', 13, 10, 0
s_press  db 'Press any key...', 0

; ---------- process management ----------
MAXP     equ 5
p_cnt    dw 0
p_pid    times 5 dw 0           ; Parallel word arrays (2 bytes per process)
p_at     times 5 dw 0
p_bt     times 5 dw 0
p_mem    times 5 dw 0
p_st     times 5 dw 0
p_ft     times 5 dw 0
p_wt     times 5 dw 0
p_tat    times 5 dw 0
p_in     times 5 dw 0           ; 1 = currently loaded in memory
sum_wt   dw 0
sum_tat  dw 0

s_ptitle  db '-- Process Management (FCFS) --', 13, 10, 0
s_pcount  db 'Processes added: ', 0
s_pm1     db '[1] Add process', 13, 10, 0
s_pm2     db '[2] Run FCFS and show results', 13, 10, 0
s_pm3     db '[3] Clear all processes', 13, 10, 0
s_pm0     db '[0] Back', 13, 10, 0
s_full    db 'Process list is full (max 5).', 13, 10, 0
s_addp    db 'Adding process P', 0
s_arr     db 'Arrival time (0-99): ', 0
s_bur     db 'Burst time (1-99): ', 0
s_msz     db 'Memory size in KB (1-999): ', 0
s_added   db 'Process added.', 13, 10, 0
s_none    db 'No processes yet. Add one first.', 13, 10, 0
s_cleared db 'All processes cleared.', 13, 10, 0
s_gantt   db 'Gantt chart (FCFS):', 13, 10, 0
s_cella   db '| P', 0
s_cellb   db '  ', 0
s_idle    db '|Idle ', 0
s_thead   db 'PID    AT    BT    ST    FT    WT    TAT', 13, 10, 0
s_avgwt   db 'Avg WT  = ', 0
s_avgtat  db 'Avg TAT = ', 0

; ---------- memory management ----------
MAXB     equ 10
TOTMEM   equ 1000
m_cnt    dw 1                   ; Starts as 1 free 1000 KB block
m_start  times 10 dw 0
m_size   dw 1000                ; Block 0 = 1000 KB, blocks 1-9 = 0
         times 9 dw 0
m_owner  times 10 dw 0          ; 0 = free, otherwise PID
t_pid    dw 0
t_req    dw 0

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

; ---------- full simulation ----------
s_i       dw 0                  ; Byte offset (row * 2) of current process
s_d       dw 0                  ; Current simulation time for memory entry
s_cpu     dw 0                  ; Time CPU becomes free
s_slog    db 'Memory loading log:', 13, 10, 0
s_sloaded db ' loaded into memory at time ', 0
s_smem    db 'Memory after the last process was loaded:', 13, 10, 0