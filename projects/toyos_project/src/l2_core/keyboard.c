#include "keyboard.h"
#include "l1_hal/port_io.h"
#include "l1_hal/atomic.h"


static int keyboard_process_scancode(unsigned char scancode, struct keyboard_event *event);

//큐와 관련된 변수들 선언
#define SCANCODE_QUEUE_SIZE 64
struct scancode_entry {
    unsigned char scancode;
    unsigned char resync;
};
static struct scancode_entry scancode_queue[SCANCODE_QUEUE_SIZE];
/* Written exclusively by the IRQ producer. */
static unsigned char resync_pending;
//데이터를 쓸 위치
static unsigned int queue_head = 0;
//데이터를 읽을 위치
static unsigned int queue_tail = 0;

static const char scancode_table[128] = {
    [0x01] = 27,     // ESC
    [0x02] = '1',
    [0x03] = '2',
    [0x04] = '3',
    [0x05] = '4',

    [0x06] = '5',
    [0x07] = '6',
    [0x08] = '7',
    [0x09] = '8',
    [0x0A] = '9',
    [0x0B] = '0',
    [0x0C] = '-',
    [0x0D] = '=',
    [0x0E] = '\b',   // Backspace
    [0x0F] = '\t',   // Tab

    [0x10] = 'q',
    [0x11] = 'w',
    [0x12] = 'e',
    [0x13] = 'r',
    [0x14] = 't',
    [0x15] = 'y',
    [0x16] = 'u',
    [0x17] = 'i',
    [0x18] = 'o',
    [0x19] = 'p',
    [0x1A] = '[',
    [0x1B] = ']',
    [0x1C] = '\n',   // Enter

    [0x1E] = 'a',
    [0x1F] = 's',
    [0x20] = 'd',
    [0x21] = 'f',
    [0x22] = 'g',
    [0x23] = 'h',
    [0x24] = 'j',
    [0x25] = 'k',
    [0x26] = 'l',
    [0x27] = ';',
    [0x28] = '\'',
    [0x29] = '`',
    [0x2B] = '\\',

    [0x2C] = 'z',
    [0x2D] = 'x',
    [0x2E] = 'c',
    [0x2F] = 'v',

    [0x30] = 'b',
    [0x31] = 'n',
    [0x32] = 'm',
    [0x33] = ',',
    [0x34] = '.',
    [0x35] = '/',
    [0x37] = '*',    // 숫자 키패드 *
    [0x39] = ' ',    // Space
    [0x4A] = '-',    // 숫자 키패드 -
    [0x4E] = '+',    // 숫자 키패드 +
};

//shift key가 눌려있는지 caps_lock이 눌려있는지를 나타내는 변수
static int left_shift = 0;
static int right_shift = 0;
static int caps_lock = 0;
static int extended = 0;

static void queue_push(unsigned char scancode)
{
    unsigned int head = atomic_load_relaxed(&queue_head);
    unsigned int next = (head + 1) % SCANCODE_QUEUE_SIZE;
    if (next == atomic_load_acquire(&queue_tail)) {
        resync_pending = 1;
        return;
    }
    /* Keep already queued bytes. Mark the first byte after a gap. */
    scancode_queue[head] = (struct scancode_entry){scancode, resync_pending};
    resync_pending = 0;
    atomic_store_release(&queue_head, next);
}

static int queue_pop(struct scancode_entry *entry)
{
    unsigned int tail = atomic_load_relaxed(&queue_tail);
    if (tail == atomic_load_acquire(&queue_head))
        return 0;
    *entry = scancode_queue[tail];
    atomic_store_release(&queue_tail, (tail + 1) % SCANCODE_QUEUE_SIZE);
    return 1;
}

static void check_shiftlock(unsigned char scancode)
{
    if (scancode == 0x2A ) {
        left_shift = 1;
    }
    else if (scancode == 0xAA) {
        left_shift = 0;
    }
    
    if (scancode == 0x36) {
        right_shift =  1;
    }
    else if (scancode == 0xB6) {
        right_shift = 0;
    }

    if (scancode == 0x3A) {
        caps_lock = !caps_lock;
    }

}

int keyboard_poll(struct keyboard_event *event)
{
    struct scancode_entry entry;
    while (queue_pop(&entry)) {
        if (entry.resync) {
            /* A lost release/prefix must not leave a stuck modifier.
             * Keep the known Caps Lock toggle; lost events cannot be recovered. */
            left_shift = right_shift = extended = 0;
        }
        if (keyboard_process_scancode(entry.scancode, event))
            return 1;
    }
    return 0;
}

static int keyboard_process_scancode(unsigned char scancode, struct keyboard_event *event)
{
    if (scancode == 0xE0) {
        extended = 1;
        return 0;
    }
    if (extended) {
        extended = 0;
        if (scancode == 0x4B || scancode == 0x4D) {
            event->kind = scancode == 0x4B ? KEY_LEFT : KEY_RIGHT;
            event->ch = 0;
            return 1;
        }
        return 0;
    }
    /* Extended fake Shift bytes (e.g. Print Screen) are not modifiers. */
    check_shiftlock(scancode);
    int uppercase = (left_shift || right_shift) ^ caps_lock;
    if (scancode & 0x80)
        return 0;
    char ascii = scancode_table[scancode];
    if (!ascii)
        return 0;
    if (ascii >= 'a' && ascii <= 'z' && uppercase)
        ascii -= 32;
    event->kind = KEY_CHAR;
    event->ch = ascii;
    return 1;
}

void keyboard_handler(void)
{    
    unsigned char scancode = inb(0x60);
    
    //IRQ입력에 대한 처리
    queue_push(scancode);

    /* EOI is sent by the interrupt dispatcher. */
}
