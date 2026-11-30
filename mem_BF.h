#ifndef MEM_BF_H
#define MEM_BF_H

#include <stdint.h>

#define MEM_MAX_BLOCKS  16
#define MEM_TOTAL_KB    1000
#define MEM_UNIT_KB     20
#define MEM_BITMAP_BITS (MEM_TOTAL_KB / MEM_UNIT_KB) /* 50 units */

/* Freestanding Best Fit Memory Management API (cdecl for NASM kernel.asm) */
void     __cdecl mem_init(void);
void     __cdecl mem_menu(void);
uint16_t __cdecl mem_alloc_best_fit(uint16_t pid, uint16_t req_kb, uint16_t verbose);
uint16_t __cdecl mem_free_pid(uint16_t pid, uint16_t verbose);
void     __cdecl mem_show_map(void);
void     __cdecl mem_show_bitmap(void);

#endif
