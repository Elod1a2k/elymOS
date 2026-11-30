/* file_CLD.c - File Management (Create, List, Delete) */

#include "os_io.h"

#define MAXF 8

int f_used[MAXF] = {0};         /* 1 = slot taken, 0 = empty */
unsigned int f_size[MAXF] = {0};
char f_name[MAXF][16];          /* max 8 chars + null terminator */
char temp_name[9];

const char msg_title[]   = "-- File Management --\r\n";
const char msg_m1[]      = "[1] Create file\r\n";
const char msg_m2[]      = "[2] List files\r\n";
const char msg_m3[]      = "[3] Delete file\r\n";
const char msg_m0[]      = "[0] Back\r\n";
const char msg_choice[]  = "Choice: ";
const char msg_bad[]     = "Invalid choice. Try again.\r\n";
const char msg_fname[]   = "File name (max 8 characters): ";
const char msg_fsize[]   = "File size in KB (1-9999): ";
const char msg_created[] = "File created.\r\n";
const char msg_exists[]  = "A file with that name already exists.\r\n";
const char msg_full[]    = "File list is full (max 8).\r\n";
const char msg_header[]  = "NAME      SIZE (KB)\r\n";
const char msg_none[]    = "No files yet.\r\n";
const char msg_deleted[] = "File deleted.\r\n";
const char msg_nofile[]  = "File not found.\r\n";

/* Ask the user for a file name (keeps asking if blank) */
void ask_file_name(void) {
    while (1) {
        c_print_str(msg_fname);
        c_read_str(temp_name, 8);
        if (temp_name[0] != '\0') {
            break;
        }
    }
}

/* Search for temp_name in the file table; returns index or -1 */
int find_file(void) {
    int i, j;

    for (i = 0; i < MAXF; i++) {
        if (f_used[i] == 0) {
            continue;
        }

        j = 0;
        while (temp_name[j] == f_name[i][j]) {
            if (temp_name[j] == '\0') {
                return i;       /* matched all characters */
            }
            j++;
        }
    }
    return -1;
}

/* Create a new file entry */
void file_create(void) {
    int i, slot = -1;
    unsigned int size;

    ask_file_name();

    /* Check if the file name already exists */
    if (find_file() != -1) {
        c_print_str(msg_exists);
        c_wait_key();
        return;
    }

    /* Look for an empty slot */
    for (i = 0; i < MAXF; i++) {
        if (f_used[i] == 0) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        c_print_str(msg_full);
        c_wait_key();
        return;
    }

    /* Get a valid file size (at least 1 KB) */
    do {
        c_print_str(msg_fsize);
        size = c_read_num();
    } while (size < 1);

    /* Save file info into the table */
    f_used[slot] = 1;
    f_size[slot] = size;

    for (i = 0; temp_name[i] != '\0'; i++) {
        f_name[slot][i] = temp_name[i];
    }
    f_name[slot][i] = '\0';

    c_print_str(msg_created);
    c_wait_key();
}

/* Display all saved files and their sizes */
void file_list(void) {
    int i, j, len;
    int count = 0;

    c_print_str(msg_header);

    for (i = 0; i < MAXF; i++) {
        if (f_used[i] == 0) {
            continue;
        }

        count++;
        len = 0;
        while (f_name[i][len] != '\0') {
            c_print_char(f_name[i][len]);
            len++;
        }

        /* Add spaces so the size column lines up */
        for (j = len; j < 10; j++) {
            c_print_char(' ');
        }

        c_print_num(f_size[i]);
        c_print_nl();
    }

    if (count == 0) {
        c_print_str(msg_none);
    }
    c_wait_key();
}

/* Delete a file by name */
void file_delete(void) {
    int slot;

    ask_file_name();
    slot = find_file();

    if (slot == -1) {
        c_print_str(msg_nofile);
    } else {
        f_used[slot] = 0;
        f_size[slot] = 0;
        c_print_str(msg_deleted);
    }
    c_wait_key();
}

/* File Management submenu (called from kernel.asm) */
void __cdecl file_menu(void) {
    char choice;

    while (1) {
        c_clear_screen();
        c_print_str(msg_title);
        c_print_str(msg_m1);
        c_print_str(msg_m2);
        c_print_str(msg_m3);
        c_print_str(msg_m0);
        c_print_str(msg_choice);

        choice = (char)c_read_key();
        c_print_char(choice);
        c_print_nl();

        if (choice == '1') {
            file_create();
        } else if (choice == '2') {
            c_clear_screen();
            file_list();
        } else if (choice == '3') {
            file_delete();
        } else if (choice == '0') {
            return;
        } else {
            c_print_str(msg_bad);
            c_wait_key();
        }
    }
}