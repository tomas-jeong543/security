#ifndef CONSOLE_H
#define CONSOLE_H


void put_char(char c);
void print_string(const char* str);
void clear_screen(void);
void scroll_screen(void);
void console_move_cursor(int delta);

#endif
