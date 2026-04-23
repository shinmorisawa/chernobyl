#include "input.h"
#include "ctrl.h"
#include "reactor.h"
#include <unistd.h>
#include <string.h>

extern bool is_running;

char cmdline[CMDLINE_MAX] = {0};
static int cmd_ptr = 0;

extern Reactor reactor;

void update_input(void) {
    char c;
    if (read(STDIN_FILENO, &c, 1) > 0) {
        if (c == 'w') {
            for (int y = 0; y < 32; y++) {
                for (int x = 0; x < 32; x++) {
                    Channel* c = &reactor.core[y][x];
                    if (c->type == RC_MAN || c->type == RC_AUTO)
                        c->target_rod_pos = 1.0; // fully withdrawn
                }
            }
        }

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
