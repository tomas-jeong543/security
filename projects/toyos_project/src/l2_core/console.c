#include "console.h"
#include "l1_hal/vga_hw.h"
#define MAX_ROW 25
#define MAX_COL 80

//clear screen에 맞춰서 row와 col을 초기화하기 위해서 프로그램 전체의 전역변수로 설정함
static int row = 0;
static int col = 0;


static void update_cursor(void)
{
    vga_hw_cursor(row * MAX_COL + col);
}

void put_char(char c)
{

    int index;

    // Backspace
    if (c == '\b') {
        if (row > 0 || col > 0) {
            console_move_cursor(-1);
            index = row * MAX_COL + col;
            vga_hw_write(index, (0x07 << 8) | ' ');
        }
        update_cursor();
        return;
    }

    // Enter
    if (c == '\n') {
        if (row < MAX_ROW - 1) {
            row++;
            col = 0;
        }
        else {
            scroll_screen();
        }

        update_cursor();
        return;
    }

    // 일반 문자
    index = row * MAX_COL + col;
    vga_hw_write(index, (0x07 << 8) | (unsigned char)c);

    // 다음 출력 위치로 이동
    if (col < MAX_COL - 1) {
        col++;
    }
    else if (row < MAX_ROW - 1) {
        col = 0;
        row++;
    }
    else {
        scroll_screen();
    }

    update_cursor();
    return;
}

void scroll_screen(void) {

    for (int i = 0; i < 25; i++) {
        if (i != 24) {
            for (int j = 0; j < 80; j++) {
                vga_hw_write(i * 80 + j, vga_hw_read((i + 1) * 80 + j));
            }
        }
        else {
            for (int j = 0; j < 80; j++) {
                vga_hw_write(i * 80 + j, (0x07 << 8) | ' ');
            }
        }
    }

    row = 24;
    col = 0;
    update_cursor();
}

void print_string(const char* str)
{
    int i = 0;

    while (str[i] != '\0') {
        put_char(str[i++]);
    }
}

void clear_screen(void)
{

    for (int i = 0; i < MAX_ROW * MAX_COL; i++) {
        vga_hw_write(i, (0x07 << 8) | ' ');
    }

    row = 0;
    col = 0;
    update_cursor();
}

/* Move by character cells, including across wrapped rows. */
void console_move_cursor(int delta)
{
    int position = row * MAX_COL + col;
    if (delta < -position)
        position = 0;
    else if (delta >= MAX_ROW * MAX_COL - position)
        position = MAX_ROW * MAX_COL - 1;
    else
        position += delta;
    row = position / MAX_COL;
    col = position % MAX_COL;
    update_cursor();
}
