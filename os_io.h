#ifndef OS_IO_H
#define OS_IO_H

#include <stdint.h>

/* BIOS I/O routines from IO.inc, exposed via c_bridge.inc */
void     __cdecl c_clear_screen(void);
void     __cdecl c_print_char(char ch);
void     __cdecl c_print_nl(void);
void     __cdecl c_print_str(const char *s);
void     __cdecl c_print_num(uint16_t n);
void     __cdecl c_print_pad6(uint16_t n);
uint16_t __cdecl c_read_key(void);
void     __cdecl c_wait_key(void);
uint16_t __cdecl c_read_num(void);
void     __cdecl c_read_str(char *buf, uint16_t max_len);

#endif