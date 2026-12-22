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
}
