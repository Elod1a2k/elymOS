/* process_FCFS.c - Process Management (FCFS), Full Simulation & elymOS\FCFS> Shell */

#include "os_io.h"
#include "memory_BF.h"

#define MAXP 5

typedef struct {
    unsigned int pid;
    unsigned int at;
    unsigned int bt;
    unsigned int mem;
    unsigned int st;
    unsigned int ft;
    unsigned int wt;
    unsigned int tat;
    unsigned int in_mem;
} Process;

static Process p[MAXP];
static unsigned int p_cnt = 0;

static const char s_full[]    = "Error: Process list is full (max 5).\r\n";
static const char s_badarg[]  = "Error: AT must be 0-99, BT 1-99, MEM 1-999 KB.\r\n";
static const char s_added[]   = "Added process P";
static const char s_none[]    = "No processes queued. Enter 'fcfs' and use: add <at> <bt> <mem>\r\n";
static const char s_cleared[] = "All processes cleared.\r\n";
static const char s_qhead[]   = "PID    AT    BT    MEM(KB)\r\n";
static const char s_gantt[]   = "Gantt chart (FCFS):\r\n";
static const char s_cella[]   = "| P";
static const char s_cellb[]   = "  ";
static const char s_idle[]    = "|Idle ";
static const char s_thead[]   = "PID    AT    BT    ST    FT    WT    TAT\r\n";
static const char s_avgwt[]   = "Avg WT  = ";
static const char s_avgtat[]  = "Avg TAT = ";
static const char s_slog[]    = "Memory loading log:\r\n";
static const char s_sloaded[] = " loaded into memory at time ";
static const char s_smem[]    = "Memory after the last process was loaded:\r\n";
static const char s_sfail[]   = "Simulation stopped: process cannot fit in memory.\r\n";

static char fcfs_buf[65];
static char *fcfs_argv[5];

/* Prints total / p_cnt with 2 decimal places using 16-bit integer math */
static void print_avg(unsigned int total) {
    unsigned int whole = total / p_cnt;
    unsigned int rem   = total % p_cnt;
    unsigned int dec   = (rem * 100) / p_cnt;

    c_print_num(whole);
    c_print_char('.');
    if (dec < 10) c_print_char('0');
    c_print_num(dec);
}

/* Bubble sort by arrival time (keeps entry order on ties) */
static void proc_sort(void) {
    unsigned int i, j;
    Process temp;

    for (i = 0; i + 1 < p_cnt; i++) {
        for (j = 0; j + 1 < p_cnt - i; j++) {
            if (p[j].at > p[j + 1].at) {
                temp = p[j];
                p[j] = p[j + 1];
                p[j + 1] = temp;
            }
        }
    }
}

/* Computes start, finish, turnaround, and waiting times */
static void proc_fcfs(void) {
    unsigned int i;
    unsigned int cur_time = 0;

    proc_sort();
    for (i = 0; i < p_cnt; i++) {
        if (cur_time < p[i].at) {
            cur_time = p[i].at;
        }
        p[i].st  = cur_time;
        p[i].ft  = p[i].st + p[i].bt;
        cur_time = p[i].ft;
        p[i].tat = p[i].ft - p[i].at;
        p[i].wt  = p[i].tat - p[i].bt;
    }
}

/* Prints 6-column aligned Gantt chart */
static void proc_show_gantt(void) {
    unsigned int i;
    unsigned int prev_ft = 0;

    c_print_str(s_gantt);
    for (i = 0; i < p_cnt; i++) {
        if (p[i].st > prev_ft) {
            c_print_str(s_idle);
        }
        c_print_str(s_cella);
        c_print_num(p[i].pid);
        c_print_str(s_cellb);
        prev_ft = p[i].ft;
    }
    c_print_char('|');
    c_print_nl();

    prev_ft = 0;
    for (i = 0; i < p_cnt; i++) {
        if (p[i].st > prev_ft) {
            c_print_pad6(prev_ft);
        }
        c_print_pad6(p[i].st);
        prev_ft = p[i].ft;
    }
    c_print_num(prev_ft);
    c_print_nl();
}

/* Prints process table and average WT/TAT */
static void proc_show_table(void) {
    unsigned int i;
    unsigned int sum_wt = 0;
    unsigned int sum_tat = 0;

    c_print_str(s_thead);
    for (i = 0; i < p_cnt; i++) {
        c_print_char('P');
        c_print_pad6(p[i].pid);
        c_print_pad6(p[i].at);
        c_print_pad6(p[i].bt);
        c_print_pad6(p[i].st);
        c_print_pad6(p[i].ft);
        c_print_pad6(p[i].wt);
        c_print_num(p[i].tat);
        c_print_nl();

        sum_wt  += p[i].wt;
        sum_tat += p[i].tat;
    }

    c_print_nl();
    c_print_str(s_avgwt);
    print_avg(sum_wt);
    c_print_nl();
    c_print_str(s_avgtat);
    print_avg(sum_tat);
    c_print_nl();
}

void __cdecl proc_add_cmd(uint16_t at, uint16_t bt, uint16_t mem) {
    if (p_cnt >= MAXP) {
        c_print_str(s_full);
        return;
    }
    if (at > 99 || bt < 1 || bt > 99 || mem < 1 || mem > 999) {
        c_print_str(s_badarg);
        return;
    }

    p[p_cnt].pid = p_cnt + 1;
    p[p_cnt].at  = at;
    p[p_cnt].bt  = bt;
    p[p_cnt].mem = mem;
    p_cnt++;

    c_print_str(s_added);
    c_print_num(p_cnt);
    c_print_nl();
}

void __cdecl proc_list_cmd(void) {
    unsigned int i;
    if (p_cnt == 0) {
        c_print_str(s_none);
        return;
    }
    c_print_str(s_qhead);
    for (i = 0; i < p_cnt; i++) {
        c_print_char('P');
        c_print_pad6(p[i].pid);
        c_print_pad6(p[i].at);
        c_print_pad6(p[i].bt);
        c_print_num(p[i].mem);
        c_print_nl();
    }
}

void __cdecl proc_run_cmd(void) {
    if (p_cnt == 0) {
        c_print_str(s_none);
        return;
    }
    proc_fcfs();
    proc_show_gantt();
    c_print_nl();
    proc_show_table();
}

void __cdecl proc_clear_cmd(void) {
    p_cnt = 0;
    c_print_str(s_cleared);
}

/* Full Simulation: FCFS + Best Fit (called from root 'elymOS>' via 'sim') */
void __cdecl sim_run_cmd(void) {
    unsigned int i, j, t, cpu_free, next_ft, found_running;

    if (p_cnt == 0) {
        c_print_str(s_none);
        return;
    }

    proc_sort();
    mem_init();
    for (i = 0; i < p_cnt; i++) {
        p[i].in_mem = 0;
    }
    cpu_free = 0;

    c_print_str(s_slog);
    for (i = 0; i < p_cnt; i++) {
        t = p[i].at;

        while (1) {
            for (j = 0; j < i; j++) {
                if (p[j].in_mem && p[j].ft <= t) {
                    mem_free_pid(p[j].pid, 0);
                    p[j].in_mem = 0;
                }
            }

            if (mem_alloc_best_fit(p[i].pid, p[i].mem, 0)) {
                break;
            }

            next_ft = 0xFFFF;
            found_running = 0;
            for (j = 0; j < i; j++) {
                if (p[j].in_mem && p[j].ft < next_ft) {
                    next_ft = p[j].ft;
                    found_running = 1;
                }
            }
            if (!found_running) {
                c_print_str(s_sfail);
                return;
            }
            t = next_ft;
        }

        p[i].st  = (t > cpu_free) ? t : cpu_free;
        p[i].ft  = p[i].st + p[i].bt;
        cpu_free = p[i].ft;
        p[i].tat = p[i].ft - p[i].at;
        p[i].wt  = p[i].tat - p[i].bt;
        p[i].in_mem = 1;

        c_print_char('P');
        c_print_num(p[i].pid);
        c_print_str(s_sloaded);
        c_print_num(t);
        c_print_nl();
    }

    c_print_nl();
    c_print_str(s_smem);
    mem_show_map();
    c_print_nl();
    proc_show_gantt();
    c_print_nl();
    proc_show_table();
}

static int fcfs_str_eq(const char *a, const char *b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}

static int fcfs_parse_uint(const char *s, uint16_t *out) {
    uint16_t val = 0;
    uint16_t d;
    if (!s || *s == '\0') return 0;
    while (*s) {
        if (*s < '0' || *s > '9') return 0;
        d = (uint16_t)(*s - '0');
        if (val > 6553 || (val == 6553 && d > 5)) return 0;
        val = (uint16_t)(val * 10 + d);
        s++;
    }
    *out = val;
    return 1;
}

static int fcfs_tokenize(char *line) {
    int n = 0;
    while (*line && n < 5) {
        while (*line == ' ' || *line == '\t') *line++ = '\0';
        if (*line == '\0') break;
        fcfs_argv[n++] = line;
        while (*line && *line != ' ' && *line != '\t') line++;
    }
    return n;
}

void __cdecl fcfs_shell(void) {
    int n;
    static uint16_t at, bt, mem;

    c_print_str("Process Management (FCFS) - type 'help' for commands, 'exit' to return.\r\n");

    while (1) {
        c_print_str("elymOS\\FCFS> ");
        c_read_str(fcfs_buf, 64);
        n = fcfs_tokenize(fcfs_buf);
        if (n == 0) continue;

        if (fcfs_str_eq(fcfs_argv[0], "exit")) {
            return;
        } else if (fcfs_str_eq(fcfs_argv[0], "cls")) {
            c_clear_screen();
        } else if (fcfs_str_eq(fcfs_argv[0], "help")) {
            c_print_str("FCFS Commands:\r\n");
            c_print_str("  add <at> <bt> <mem>   Add process (AT 0-99, BT 1-99, MEM 1-999)\r\n");
            c_print_str("  list                  Show queued processes\r\n");
            c_print_str("  run                   Run FCFS & show Gantt/table\r\n");
            c_print_str("  clear                 Clear all processes\r\n");
            c_print_str("  cls                   Clear screen\r\n");
            c_print_str("  exit                  Return to elymOS>\r\n");
        } else if (fcfs_str_eq(fcfs_argv[0], "add")) {
            if (n < 4 || !fcfs_parse_uint(fcfs_argv[1], &at) ||
                !fcfs_parse_uint(fcfs_argv[2], &bt) || !fcfs_parse_uint(fcfs_argv[3], &mem)) {
                c_print_str("Usage: add <at> <bt> <mem>\r\n");
            } else {
                proc_add_cmd(at, bt, mem);
            }
        } else if (fcfs_str_eq(fcfs_argv[0], "list")) {
            proc_list_cmd();
        } else if (fcfs_str_eq(fcfs_argv[0], "run")) {
            proc_run_cmd();
        } else if (fcfs_str_eq(fcfs_argv[0], "clear")) {
            proc_clear_cmd();
        } else {
            c_print_str("Unknown FCFS command. Type 'help'.\r\n");
        }
    }
}