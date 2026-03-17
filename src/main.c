#include "terminal.h"
#include "input.h"
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>

bool is_running = true;

void sig_handler(int signum) {
    (void)signum;
    is_running = false;
}

u64 get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (u64)ts.tv_sec * 1000 + (u64)ts.tv_nsec / 10000000;
}

int main() {
    srand(time(NULL));
    terminal_init();

    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);

    u16 w,h;
    terminal_get_size(&w, &h);

    printf("%dx%d\n", w, h);

    u64 now = get_time_ms();
    u64 last = now;

    while (is_running) {
        update_input();

        now = get_time_ms();

        if (now - 100 <= last) {
            last = now;
            reactor_tick();
        }

        terminal_move(1, h);
        printf("\r > %s_\033[K", input_get_cmdline());
        terminal_flush();

        usleep(1000);
    }

    return 0;
}
