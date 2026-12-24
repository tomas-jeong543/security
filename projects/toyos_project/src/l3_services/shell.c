#include"shell.h"
#include "l2_core/console.h"

#define COMMAND_COUNT \
    (sizeof(command_table) / sizeof(command_table[0]))
#define INPUT_SIZE 128


//명령어 구조체 -> 이름, 핸들러 그리고 help명령어에서 보여줄 설명을 가지고 있다.;
typedef struct {
    const char* name;
    void (*handler)(const char* args);
    const char* description;
} Command;

//명령어 처리 관련 핸들러 함수
static void cmd_help(const char* args);
static void cmd_clear(const char* args);
static void cmd_version(const char* args);
static void cmd_echo(const char* args);


static int command_equal(const char* a, const char* b);
static void shell_print_prompt(void);

//버퍼 관련된 전역 변수
static char input_buffer[INPUT_SIZE];
/* Cursor is an insertion index; length excludes the NUL terminator. */
static int input_length;
static int input_cursor;

static const Command command_table[] = {
    {"help", cmd_help, "Show available commands"},
    {"clear", cmd_clear, "Clear the screen"},
    {"version",cmd_version, "Print the version of OS"},
    {"echo", cmd_echo, "Print text"}
};



static int command_equal(const char* input, const char* command)
{
    int idx = 0;

    while (!(input[idx] == ' ' || input[idx] == '\0')) {
        if (input[idx] != command[idx]) {
            return 0;
        }
        else {
            idx++;
        }
    }
    return command[idx] == '\0' ? idx : 0;
}


void shell_execute(const char* command)
{
    int idx;
   
    for (unsigned i = 0; i < COMMAND_COUNT; i++) {
      
        idx = command_equal(command, command_table[i].name);

        if (idx > 0) {

            const char* ptr = command + idx;

            // 인수 앞의 공백 제거
            while (*ptr == ' ') {
                ptr++;
            }
            
            command_table[i].handler(ptr);


            return;
        }
    }

    print_string("Unknown command\n");
}

static void cmd_help(const char* args) {
    
    (void)args;  // 사용하지 않는 인수

    for (unsigned i = 0; i < COMMAND_COUNT; i++) {
        print_string(command_table[i].name);
        print_string(": ");
        print_string(command_table[i].description);
        put_char('\n');
    }
}
static void cmd_clear(const char* args) {

    (void)args;  // 사용하지 않는 인수
    clear_screen();
}

static void cmd_version(const char* args)
{
    (void)args;  // 사용하지 않는 인수
    print_string("ToyOS Version 0.1\n");
}

static void cmd_echo(const char* args)
{
    print_string(args);
    put_char('\n');


}

void shell_move_cursor_left(void)
{
    if (input_cursor > 0) {
        --input_cursor;
        console_move_cursor(-1);
    }
}

void shell_move_cursor_right(void)
{
    if (input_cursor < input_length) {
        ++input_cursor;
        console_move_cursor(1);
    }
}

void shell_handle_char(char ascii)
{
    if (ascii == '\b') {
        if (input_cursor == 0)
            return;
        --input_cursor;
        console_move_cursor(-1);
        for (int i = input_cursor; i < input_length - 1; ++i)
            input_buffer[i] = input_buffer[i + 1];
        input_buffer[--input_length] = '\0';

        /* Redraw the suffix and erase the stale last character. */
        print_string(input_buffer + input_cursor);
        put_char(' ');
        console_move_cursor(-(input_length - input_cursor + 1));
        return;
    }

    if (ascii == '\n') {
        /* Enter always submits the complete line, even from its middle. */
        console_move_cursor(input_length - input_cursor);
        put_char('\n');
        if (input_length > 0)
            shell_execute(input_buffer);
        input_length = input_cursor = 0;
        input_buffer[0] = '\0';
        shell_print_prompt();
        return;
    }

    if (ascii >= 32 && ascii <= 126 && input_length < INPUT_SIZE - 1) {
        for (int i = input_length; i > input_cursor; --i)
            input_buffer[i] = input_buffer[i - 1];
        input_buffer[input_cursor++] = ascii;
        input_buffer[++input_length] = '\0';

        print_string(input_buffer + input_cursor - 1);
        console_move_cursor(-(input_length - input_cursor));
    }
}

static void shell_print_prompt(void)
{
    print_string("Toy_OS> ");
}

void shell_init(void)
{
    input_length = input_cursor = 0;
    input_buffer[0] = '\0';
    shell_print_prompt();
}

