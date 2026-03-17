#include "input.h"
#include "ctrl.h"
#include <unistd.h>
#include <string.h>

extern bool is_running;

char cmdline[CMDLINE_MAX] = {0};
static int cmd_ptr = 0;

void update_input(void) {
    char c;
    if (read(STDIN_FILENO, &c, 1) > 0) {
        if (c == '\n' || c == '\r') {
            cmdline[cmd_ptr] = '\0';
            ctrl_eval(cmdline);
            memset(cmdline, 0, sizeof(cmdline));
            cmd_ptr = 0;
        } else if (c == 127 || c == 8) {
            if (cmd_ptr > 0) {
                cmd_ptr--;
                cmdline[cmd_ptr] = '\0';
            }
        } else if (c >= 32 && c <= 126 && cmd_ptr < (CMDLINE_MAX - 1)) {
            cmdline[cmd_ptr++] = c;
        }
    }
}

char* input_get_cmdline(void) {
    return cmdline;
}
