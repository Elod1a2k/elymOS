/* file_CLD.c - File Management (Create, List, Delete) & elymOS\FILE> Shell */

#include "os_io.h"

#define MAXF 8

static int f_used[MAXF] = {0};
static unsigned int f_size[MAXF] = {0};
static char f_name[MAXF][16];

static const char msg_created[] = "File created.\r\n";
static const char msg_exists[]  = "Error: File already exists.\r\n";
static const char msg_full[]    = "Error: File list is full (max 8).\r\n";
static const char msg_badname[] = "Error: File name must be 1-8 characters.\r\n";
static const char msg_badsize[] = "Error: File size must be 1-9999 KB.\r\n";
static const char msg_header[]  = "NAME      SIZE (KB)\r\n";
static const char msg_none[]    = "No files yet.\r\n";
static const char msg_deleted[] = "File deleted.\r\n";
static const char msg_nofile[]  = "Error: File not found.\r\n";

static char file_buf[65];
static char *file_argv[4];

static int str_len(const char *s) {
    int n = 0;
    while (s[n] != '\0') n++;
    return n;
}

static int file_str_eq(const char *a, const char *b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}

static int file_parse_uint(const char *s, uint16_t *out) {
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

static int file_tokenize(char *line) {
    int n = 0;
    while (*line && n < 4) {
        while (*line == ' ' || *line == '\t') *line++ = '\0';
        if (*line == '\0') break;
        file_argv[n++] = line;
        while (*line && *line != ' ' && *line != '\t') line++;
    }
    return n;
}

static int find_file_by_name(const char *name) {
    int i, j;
    for (i = 0; i < MAXF; i++) {
        if (f_used[i] == 0) continue;
        j = 0;
        while (name[j] == f_name[i][j]) {
            if (name[j] == '\0') return i;
            j++;
        }
    }
    return -1;
}

void __cdecl file_create_cmd(const char *name, uint16_t size) {
    int i, len, slot = -1;

    len = str_len(name);
    if (len < 1 || len > 8) {
        c_print_str(msg_badname);
        return;
    }
    if (size < 1 || size > 9999) {
        c_print_str(msg_badsize);
        return;
    }
    if (find_file_by_name(name) != -1) {
        c_print_str(msg_exists);
        return;
    }

    for (i = 0; i < MAXF; i++) {
        if (f_used[i] == 0) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        c_print_str(msg_full);
        return;
    }

    f_used[slot] = 1;
    f_size[slot] = size;
    for (i = 0; i <= len; i++) {
        f_name[slot][i] = name[i];
    }
    c_print_str(msg_created);
}

void __cdecl file_list_cmd(void) {
    int i, j, len;
    int count = 0;

    c_print_str(msg_header);
    for (i = 0; i < MAXF; i++) {
        if (f_used[i] == 0) continue;
        count++;

        len = 0;
        while (f_name[i][len] != '\0') {
            c_print_char(f_name[i][len]);
            len++;
        }
        for (j = len; j < 10; j++) {
            c_print_char(' ');
        }
        c_print_num(f_size[i]);
        c_print_nl();
    }

    if (count == 0) {
        c_print_str(msg_none);
    }
}

void __cdecl file_delete_cmd(const char *name) {
    int slot = find_file_by_name(name);
    if (slot == -1) {
        c_print_str(msg_nofile);
    } else {
        f_used[slot] = 0;
        f_size[slot] = 0;
        c_print_str(msg_deleted);
    }
}

void __cdecl file_shell(void) {
    int n;
    static uint16_t sz;

    c_print_str("File Management - type 'help' for commands, 'exit' to return.\r\n");

    while (1) {
        c_print_str("elymOS\\FILE> ");
        c_read_str(file_buf, 64);
        n = file_tokenize(file_buf);
        if (n == 0) continue;

        if (file_str_eq(file_argv[0], "exit")) {
            return;
        } else if (file_str_eq(file_argv[0], "cls")) {
            c_clear_screen();
        } else if (file_str_eq(file_argv[0], "help")) {
            c_print_str("FILE Commands:\r\n");
            c_print_str("  touch <name> <kb>   Create file (max 8 chars, 1-9999 KB)\r\n");
            c_print_str("  ls                  List stored files\r\n");
            c_print_str("  rm <name>           Delete file\r\n");
            c_print_str("  cls                 Clear screen\r\n");
            c_print_str("  exit                Return to elymOS>\r\n");
        } else if (file_str_eq(file_argv[0], "touch")) {
            if (n < 3 || !file_parse_uint(file_argv[2], &sz)) {
                c_print_str("Usage: touch <name> <kb>\r\n");
            } else {
                file_create_cmd(file_argv[1], sz);
            }
        } else if (file_str_eq(file_argv[0], "ls")) {
            file_list_cmd();
        } else if (file_str_eq(file_argv[0], "rm")) {
            if (n < 2) {
                c_print_str("Usage: rm <name>\r\n");
            } else {
                file_delete_cmd(file_argv[1]);
            }
        } else {
            c_print_str("Unknown FILE command. Type 'help'.\r\n");
        }
    }
}