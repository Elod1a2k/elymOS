/* mem_BF.c - Best Fit Memory Management (Freestanding 16-bit C for elymOS)
 *
 * Implements Dynamic Partitioning with:
 *   - Contiguous partition table (block splitting + adjacent free coalescing)
 *   - Synchronized Allocation Bitmap (20 KB per bit, 50 bits = 1000 KB)
 *   - Detailed Best Fit candidate evaluation & fragmentation statistics
 *
 * Uses only os_io.h BIOS I/O routines (no DOS/Windows stdlib).
 */

#include "os_io.h"
#include "mem_BF.h"

/* Partition table arrays (sorted by start address) */
static uint16_t b_cnt = 1;
static uint16_t b_start[MEM_MAX_BLOCKS] = {0};
static uint16_t b_size[MEM_MAX_BLOCKS]  = {MEM_TOTAL_KB};
static uint16_t b_owner[MEM_MAX_BLOCKS] = {0}; /* 0 = Free, >0 = PID */

/* Allocation bitmap: 1 = Allocated, 0 = Free */
static uint8_t m_bitmap[MEM_BITMAP_BITS] = {0};

/* UI Strings */
static const char s_mtitle[]  = "-- Memory Management (Best Fit) --\r\n";
static const char s_mm1[]     = "[1] Allocate memory (Best Fit)\r\n";
static const char s_mm2[]     = "[2] Free memory by PID\r\n";
static const char s_mm3[]     = "[3] Show memory map & stats\r\n";
static const char s_mm4[]     = "[4] Show allocation bitmap\r\n";
static const char s_mm5[]     = "[5] Reset memory\r\n";
static const char s_mm0[]     = "[0] Back\r\n";
static const char s_choice[]  = "Choice: ";
static const char s_bad[]     = "Invalid choice. Try again.\r\n";

static const char s_mpid[]    = "Process ID (1-99): ";
static const char s_msize[]   = "Memory size in KB (1-1000): ";
static const char s_search[]  = "Best Fit candidates:\r\n";
static const char s_cand1[]   = "  Blk ";
static const char s_cand2[]   = " | Start ";
static const char s_cand3[]   = " KB | Size ";
static const char s_cand4[]   = " KB | Left ";
static const char s_cand5[]   = " KB\r\n";
static const char s_chosen[]  = "=> Selected Blk ";
static const char s_malloc[]  = "Memory allocated.\r\n";
static const char s_mfail[]   = "Not enough contiguous memory.\r\n";
static const char s_mfull[]   = "Block table full (max 16).\r\n";
static const char s_mfreed[]  = "Memory freed & coalesced.\r\n";
static const char s_mnone[]   = "No memory held by that PID.\r\n";
static const char s_mreset[]  = "Memory reset (1000 KB free).\r\n";

static const char s_mmap[]    = "Memory map (total 1000 KB):\r\n";
static const char s_mhead[]   = "START  SIZE   OWNER\r\n";
static const char s_free[]    = "Free";
static const char s_pidpfx[]  = "P";
static const char s_stats1[]  = "Used: ";
static const char s_stats2[]  = " KB | Free: ";
static const char s_stats3[]  = " KB | Largest Free: ";
static const char s_stats4[]  = " KB\r\n";
static const char s_extfrag[] = "External Fragmentation: ";
static const char s_kb_nl[]   = " KB\r\n";

static const char s_bmhead[]  = "Allocation Bitmap (20 KB/bit, 1=Used, 0=Free):\r\n";

/* Synchronize allocation bitmap from the partition table */
static void sync_bitmap(void) {
    uint16_t i, u, start_u, end_u;

    for (i = 0; i < MEM_BITMAP_BITS; i++) {
        m_bitmap[i] = 0;
    }

    for (i = 0; i < b_cnt; i++) {
        if (b_owner[i] != 0) {
            start_u = b_start[i] / MEM_UNIT_KB;
            end_u   = (b_start[i] + b_size[i] + MEM_UNIT_KB - 1) / MEM_UNIT_KB;
            if (end_u > MEM_BITMAP_BITS) {
                end_u = MEM_BITMAP_BITS;
            }
            for (u = start_u; u < end_u; u++) {
                m_bitmap[u] = 1;
            }
        }
    }
}

/* Merge any adjacent free blocks in the partition table */
static void coalesce_blocks(void) {
    uint16_t i = 0;
    uint16_t j;

    while (i + 1 < b_cnt) {
        if (b_owner[i] == 0 && b_owner[i + 1] == 0) {
            b_size[i] += b_size[i + 1];
            for (j = i + 1; j + 1 < b_cnt; j++) {
                b_start[j] = b_start[j + 1];
                b_size[j]  = b_size[j + 1];
                b_owner[j] = b_owner[j + 1];
            }
            b_cnt--;
        } else {
            i++;
        }
    }
}

/* Initialize or reset memory to one 1000 KB free block */
void __cdecl mem_init(void) {
    uint16_t i;
    b_cnt = 1;
    b_start[0] = 0;
    b_size[0]  = MEM_TOTAL_KB;
    b_owner[0] = 0;
    for (i = 1; i < MEM_MAX_BLOCKS; i++) {
        b_start[i] = 0;
        b_size[i]  = 0;
        b_owner[i] = 0;
    }
    sync_bitmap();
}

/* Best Fit Allocation: returns 1 on success, 0 on failure */
uint16_t __cdecl mem_alloc_best_fit(uint16_t pid, uint16_t req_kb, uint16_t verbose) {
    uint16_t i;
    int best_idx = -1;
    uint16_t min_leftover = MEM_TOTAL_KB + 1;
    uint16_t leftover;

    if (pid == 0 || req_kb == 0 || req_kb > MEM_TOTAL_KB) {
        if (verbose) {
            c_print_str(s_mfail);
        }
        return 0;
    }

    if (verbose) {
        c_print_str(s_search);
    }

    /* Scan all blocks to find the free block with minimum leftover */
    for (i = 0; i < b_cnt; i++) {
        if (b_owner[i] == 0 && b_size[i] >= req_kb) {
            leftover = b_size[i] - req_kb;
            if (verbose) {
                c_print_str(s_cand1);
                c_print_num(i);
                c_print_str(s_cand2);
                c_print_num(b_start[i]);
                c_print_str(s_cand3);
                c_print_num(b_size[i]);
                c_print_str(s_cand4);
                c_print_num(leftover);
                c_print_str(s_cand5);
            }
            if (leftover < min_leftover) {
                min_leftover = leftover;
                best_idx = (int)i;
            }
        }
    }

    if (best_idx == -1) {
        if (verbose) {
            c_print_str(s_mfail);
        }
        return 0;
    }

    if (verbose) {
        c_print_str(s_chosen);
        c_print_num((uint16_t)best_idx);
        c_print_nl();
    }

    /* Split block if larger than requested */
    if (b_size[best_idx] > req_kb) {
        if (b_cnt >= MEM_MAX_BLOCKS) {
            if (verbose) {
                c_print_str(s_mfull);
            }
            return 0;
        }
        for (i = b_cnt; i > (uint16_t)best_idx + 1; i--) {
            b_start[i] = b_start[i - 1];
            b_size[i]  = b_size[i - 1];
            b_owner[i] = b_owner[i - 1];
        }
        b_start[best_idx + 1] = b_start[best_idx] + req_kb;
        b_size[best_idx + 1]  = b_size[best_idx] - req_kb;
        b_owner[best_idx + 1] = 0;
        b_size[best_idx]      = req_kb;
        b_cnt++;
    }

    b_owner[best_idx] = pid;
    sync_bitmap();

    if (verbose) {
        c_print_str(s_malloc);
    }
    return 1;
}

/* Free all blocks owned by pid and coalesce adjacent free blocks */
uint16_t __cdecl mem_free_pid(uint16_t pid, uint16_t verbose) {
    uint16_t i;
    uint16_t freed = 0;

    if (pid == 0) {
        return 0;
    }

    for (i = 0; i < b_cnt; i++) {
        if (b_owner[i] == pid) {
            b_owner[i] = 0;
            freed++;
        }
    }

    if (freed == 0) {
        if (verbose) {
            c_print_str(s_mnone);
        }
        return 0;
    }

    coalesce_blocks();
    sync_bitmap();

    if (verbose) {
        c_print_str(s_mfreed);
    }
    return freed;
}

/* Display partition table and fragmentation metrics */
void __cdecl mem_show_map(void) {
    uint16_t i;
    uint16_t total_used = 0;
    uint16_t total_free = 0;
    uint16_t largest_free = 0;
    uint16_t free_holes = 0;
    uint16_t ext_frag = 0;

    c_print_str(s_mmap);
    c_print_str(s_mhead);

    for (i = 0; i < b_cnt; i++) {
        c_print_pad6(b_start[i]);
        c_print_char(' ');
        c_print_pad6(b_size[i]);
        c_print_char(' ');
        if (b_owner[i] == 0) {
            c_print_str(s_free);
            total_free += b_size[i];
            free_holes++;
            if (b_size[i] > largest_free) {
                largest_free = b_size[i];
            }
        } else {
            c_print_str(s_pidpfx);
            c_print_num(b_owner[i]);
            total_used += b_size[i];
        }
        c_print_nl();
    }

    if (free_holes > 1) {
        ext_frag = total_free - largest_free;
    }

    c_print_nl();
    c_print_str(s_stats1);
    c_print_num(total_used);
    c_print_str(s_stats2);
    c_print_num(total_free);
    c_print_str(s_stats3);
    c_print_num(largest_free);
    c_print_str(s_stats4);

    c_print_str(s_extfrag);
    c_print_num(ext_frag);
    c_print_str(s_kb_nl);
}

/* Display 50-bit allocation bitmap */
void __cdecl mem_show_bitmap(void) {
    uint16_t i;

    c_print_str(s_bmhead);
    for (i = 0; i < MEM_BITMAP_BITS; i++) {
        if (i > 0 && (i % 10) == 0) {
            c_print_char(' ');
        }
        if (i == 25) {
            c_print_nl();
        }
        c_print_char(m_bitmap[i] ? '1' : '0');
    }
    c_print_nl();
}

/* Interactive Memory Management Menu (called from kernel.asm) */
void __cdecl mem_menu(void) {
    char choice;
    uint16_t pid, req;

    while (1) {
        c_clear_screen();
        c_print_str(s_mtitle);
        c_print_str(s_mm1);
        c_print_str(s_mm2);
        c_print_str(s_mm3);
        c_print_str(s_mm4);
        c_print_str(s_mm5);
        c_print_str(s_mm0);
        c_print_str(s_choice);

        choice = (char)c_read_key();
        c_print_char(choice);
        c_print_nl();

        if (choice == '1') {
            do {
                c_print_str(s_mpid);
                pid = c_read_num();
            } while (pid < 1 || pid > 99);

            do {
                c_print_str(s_msize);
                req = c_read_num();
            } while (req < 1 || req > MEM_TOTAL_KB);

            mem_alloc_best_fit(pid, req, 1);
            c_wait_key();
        } else if (choice == '2') {
            do {
                c_print_str(s_mpid);
                pid = c_read_num();
            } while (pid < 1 || pid > 99);

            mem_free_pid(pid, 1);
            c_wait_key();
        } else if (choice == '3') {
            c_clear_screen();
            mem_show_map();
            c_wait_key();
        } else if (choice == '4') {
            c_clear_screen();
            mem_show_bitmap();
            c_wait_key();
        } else if (choice == '5') {
            mem_init();
            c_print_str(s_mreset);
            c_wait_key();
        } else if (choice == '0') {
            return;
        } else {
            c_print_str(s_bad);
            c_wait_key();
        }
    }
}
