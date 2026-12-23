/* Host-side HAL substitution. This is not an emulator boot test. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "l2_core/keyboard.h"
#include "l2_core/console.h"
#include "l3_services/shell.h"

static unsigned char key;
static unsigned short cells[2000];
static unsigned cursor;

unsigned char inb(unsigned short port)
{
    assert(port == 0x60);
    return key;
}
void outb(unsigned short port, unsigned char value) { (void)port; (void)value; }
void vga_hw_write(unsigned index, unsigned short cell) { assert(index < 2000); cells[index] = cell; }
unsigned short vga_hw_read(unsigned index) { assert(index < 2000); return cells[index]; }
void vga_hw_cursor(unsigned index) { assert(index < 2000); cursor = index; }
static void send(unsigned char scancode) { key = scancode; keyboard_handler(); }
static int screen_has(const char *search)
{
    char screen[2001];
    for (unsigned i = 0; i < 2000; ++i)
        screen[i] = (char)(cells[i] & 0xff);
    screen[2000] = 0;
    return strstr(screen, search) != 0;
}
static void expect_text(unsigned offset, const char *text)
{
    while (*text) {
        assert(offset < 2000);
        assert((cells[offset++] & 0xff) == (unsigned char)*text++);
    }
}

static void dispatch_keys(void)
{
    struct keyboard_event event;
    while (keyboard_poll(&event)) {
        switch (event.kind) {
        case KEY_CHAR: shell_handle_char(event.ch); break;
        case KEY_LEFT: shell_move_cursor_left(); break;
        case KEY_RIGHT: shell_move_cursor_right(); break;
        }
    }
}

static void command(const char *text)
{
    for (; *text; ++text) shell_handle_char(*text);
    shell_handle_char('\n');
}
int main(void)
{
    struct keyboard_event ev;
    send(0x1e); assert(keyboard_poll(&ev) && ev.kind == KEY_CHAR && ev.ch == 'a');
    send(0x9e); assert(!keyboard_poll(&ev));
    send(0x2a); send(0x1e); send(0xaa);
    assert(keyboard_poll(&ev) && ev.ch == 'A');
    assert(!keyboard_poll(&ev));
    send(0xe0); send(0x4b);
    assert(keyboard_poll(&ev) && ev.kind == KEY_LEFT);
    send(0xe0); send(0x4d);
    assert(keyboard_poll(&ev) && ev.kind == KEY_RIGHT);
    for (int i = 0; i < 70; ++i) send(0x1e);
    int count = 0;
    while (keyboard_poll(&ev)) { assert(ev.ch == 'a'); ++count; }
    assert(count == 63);
    send(0x30); assert(keyboard_poll(&ev) && ev.ch == 'b');
    assert(!keyboard_poll(&ev));
    puts("Keyboard: make/break, shift, arrow events, queue overflow and wrap PASS");

    clear_screen(); shell_init();
    assert(screen_has("Toy_OS> "));
    send(0x23); send(0x12); send(0x26); send(0x19); send(0x1c);
    dispatch_keys();
    assert(screen_has("Show available commands"));
    command("echo hello"); assert(screen_has("hello"));
    command("version"); assert(screen_has("ToyOS Version 0.1"));
    command("garbage"); assert(screen_has("Unknown command"));
    command("clear"); assert(!screen_has("Unknown command"));
    assert(screen_has("Toy_OS> "));
    shell_handle_char('x'); unsigned before = cursor;
    shell_handle_char('\b'); assert(cursor == before - 1);
    for (int i = 0; i < 200; ++i) shell_handle_char('a');
    shell_handle_char('\n');
    for (int i = 0; i < 30; ++i) print_string("scroll\n");
    assert(cursor < 2000 && screen_has("scroll"));
    puts("Console/Shell: help via key events, echo/version/unknown/clear, backspace, long input and scroll PASS");

    /* Real scan-code events exercise mid-line insert/delete and cursor bounds. */
    clear_screen(); shell_init();
    for (int i = 0; i < 3; ++i) shell_move_cursor_left();
    shell_handle_char('\b');
    assert(cursor == 8);
    expect_text(0, "Toy_OS> ");
    for (const char *p = "echo ab"; *p; ++p) shell_handle_char(*p);
    send(0xe0); send(0x4b); send(0x2a); send(0x2d); send(0xaa);
    dispatch_keys();
    expect_text(0, "Toy_OS> echo aXb");
    assert(cursor == 15);
    shell_handle_char('\b');
    expect_text(0, "Toy_OS> echo ab ");
    assert(cursor == 14);
    shell_handle_char('Y');
    expect_text(0, "Toy_OS> echo aYb");
    shell_handle_char('\n'); /* Enter before the end still executes the full buffer. */
    expect_text(80, "aYb");
    expect_text(160, "Toy_OS> ");
    assert(cursor == 168);
    shell_move_cursor_right();
    assert(cursor == 168);

    /* Console and shell both handle the 79 -> 80 boundary. */
    clear_screen();
    for (int i = 0; i < 80; ++i) put_char('z');
    assert(cursor == 80);
    put_char('\b');
    assert(cursor == 79 && (cells[79] & 0xff) == ' ');
    move_cursor_right(); assert(cursor == 80);
    move_cursor_left(); assert(cursor == 79);
    clear_screen(); shell_init();
    for (int i = 0; i < 72; ++i) shell_handle_char('a');
    assert(cursor == 80);
    shell_handle_char('\b');
    assert(cursor == 79 && (cells[79] & 0xff) == ' ');
    shell_handle_char('b');
    assert(cursor == 80 && (cells[79] & 0xff) == 'b');
    shell_move_cursor_left(); assert(cursor == 79);
    shell_move_cursor_right(); assert(cursor == 80);

    /* At screen bottom writing may scroll; logical cursor follows the text. */
    clear_screen();
    for (int i = 0; i < 24; ++i) put_char('\n');
    shell_init();
    for (int i = 0; i < 71; ++i) shell_handle_char('a');
    assert(cursor == 1999);
    shell_move_cursor_left();
    shell_handle_char('Z'); /* Redrawing the suffix scrolls once. */
    expect_text(1918, "Za");
    assert(cursor == 1919);
    shell_move_cursor_right(); assert(cursor == 1920);
    shell_handle_char('\b');
    assert(cursor == 1919 && (cells[1919] & 0xff) == ' ');
    shell_handle_char('\b');
    assert(cursor == 1918 && (cells[1918] & 0xff) == ' ');

    /* Capacity and beginning-of-line boundary protect the prompt and buffer. */
    clear_screen(); shell_init();
    for (int i = 0; i < 127; ++i) shell_handle_char('a');
    assert(cursor == 135);
    shell_move_cursor_left();
    shell_handle_char('X'); /* Full: insertion rejected. */
    assert(cursor == 134 && (cells[134] & 0xff) == 'a');
    for (int i = 0; i < 150; ++i) shell_move_cursor_left();
    assert(cursor == 8);
    shell_handle_char('\b');
    expect_text(0, "Toy_OS> a");
    for (int i = 0; i < 150; ++i) shell_move_cursor_right();
    assert(cursor == 135);
    puts("Line editing: insert/delete, Enter in middle, cursor limits, wrap, scroll and full buffer PASS");
}
