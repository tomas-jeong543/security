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
static void type(const char *text)
{
    for (; *text; ++text) shell_handle_char(*text);
}
static void command(const char *text)
{
    type(text);
    shell_handle_char('\n');
}
static void expect_cells(unsigned start, const char *text)
{
    for (; *text; ++start, ++text) {
        assert(start < 2000);
        assert((cells[start] & 0xff) == (unsigned char)*text);
    }
}
static void dispatch_events(void)
{
    struct keyboard_event ev;
    while (keyboard_poll(&ev)) {
        switch (ev.kind) {
        case KEY_CHAR: shell_handle_char(ev.ch); break;
        case KEY_LEFT: shell_move_cursor_left(); break;
        case KEY_RIGHT: shell_move_cursor_right(); break;
        }
    }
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
    /* Retain pending bytes, but resynchronize modifiers after a dropped release. */
    send(0x2a); assert(!keyboard_poll(&ev));
    for (int i = 0; i < 63; ++i) send(0x1e);
    send(0xaa);
    count = 0;
    while (keyboard_poll(&ev)) { assert(ev.ch == 'A'); ++count; }
    assert(count == 63);
    send(0x1e); assert(keyboard_poll(&ev) && ev.ch == 'a');

    /* Print Screen uses extended fake-Shift bytes, not actual Shift. */
    send(0xe0); send(0x2a); send(0xe0); send(0x37);
    send(0x1e); assert(keyboard_poll(&ev) && ev.ch == 'a');
    send(0x2a); send(0xe0); send(0xb7); send(0xe0); send(0xaa);
    send(0x1e); assert(keyboard_poll(&ev) && ev.ch == 'A');
    send(0xaa); assert(!keyboard_poll(&ev));

    /* Lost suffix of an extended key must not consume the next ordinary key. */
    for (int i = 0; i < 62; ++i) send(0x1e);
    send(0xe0); send(0x4b);
    count = 0;
    while (keyboard_poll(&ev)) { assert(ev.ch == 'a'); ++count; }
    assert(count == 62);
    send(0x30); assert(keyboard_poll(&ev) && ev.ch == 'b');
    assert(!keyboard_poll(&ev));
    puts("Keyboard: make/break, shift, arrows, overflow recovery and extended keys PASS");

    clear_screen(); shell_init();
    assert(screen_has("Toy_OS> "));
    send(0x23); send(0x12); send(0x26); send(0x19); send(0x1c);
    while (keyboard_poll(&ev)) if (ev.kind == KEY_CHAR) shell_handle_char(ev.ch);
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

    clear_screen(); shell_init(); type("echo ab");
    send(0xe0); send(0x4b); send(0x2e); dispatch_events();
    expect_cells(0, "Toy_OS> echo acb");
    assert(cursor == 15);
    shell_handle_char('\b'); expect_cells(8, "echo ab ");
    assert(cursor == 14);
    shell_handle_char('c'); shell_move_cursor_left();
    shell_handle_char('\n'); expect_cells(80, "acb");
    assert(cursor == 168);

    clear_screen(); shell_init();
    shell_move_cursor_left(); shell_handle_char('\b'); shell_move_cursor_right();
    assert(cursor == 8); expect_cells(0, "Toy_OS> ");
    for (int i = 0; i < 72; ++i) shell_handle_char('x');
    assert(cursor == 80);
    shell_handle_char('\b'); assert(cursor == 79);
    expect_cells(79, " ");
    shell_handle_char('y'); assert(cursor == 80);
    shell_move_cursor_left(); assert(cursor == 79);
    shell_move_cursor_right(); assert(cursor == 80);
    shell_move_cursor_right(); assert(cursor == 80);
    for (int i = 0; i < 200; ++i) shell_handle_char('z');
    assert(cursor == 135); /* 8-char prompt + 127-character capacity. */
    shell_handle_char('\n');

    /* A line wrapping on the bottom row stays editable after scrolling. */
    clear_screen();
    for (int i = 0; i < 24; ++i) put_char('\n');
    shell_init(); type("echo ");
    for (int i = 0; i < 67; ++i) shell_handle_char('a');
    assert(cursor == 1920);
    shell_handle_char('\b'); assert(cursor == 1919);
    expect_cells(1919, " ");
    shell_handle_char('b'); shell_move_cursor_left();
    shell_handle_char('c'); expect_cells(1919, "cb");
    shell_handle_char('\n'); assert(screen_has("cb"));

    clear_screen();
    for (int i = 0; i < 80; ++i) put_char('x');
    put_char('\b'); assert(cursor == 79); expect_cells(79, " ");
    puts("Regression: insertion, deletion, prompt bounds, wrap and scroll PASS");
}
