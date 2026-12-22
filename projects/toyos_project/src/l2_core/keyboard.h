#ifndef KEYBOARD_H
#define KEYBOARD_H

enum keyboard_event_kind { KEY_CHAR, KEY_LEFT, KEY_RIGHT };
struct keyboard_event {
    enum keyboard_event_kind kind;
    char ch;
};
void keyboard_handler(void);
int keyboard_poll(struct keyboard_event *event);
#endif
