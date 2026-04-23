#include "terminal.h"
#include "input.h"
#include "reactor.h"
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>

bool is_running = true;
u64 tab = 0;

void sig_handler(int signum) {
    (void)signum;
    is_running = false;
}

u64 get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (u64)ts.tv_sec * 1000 + (u64)ts.tv_nsec / 1000000;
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

    reactor_init();

    while (is_running) {
        terminal_get_size(&w, &h);
        update_input();

        now = get_time_ms();
        f64 dt = (now - last) / 1000.0;
        reactor_tick(dt);
        last = now;

        terminal_move(1, h - 1);
        printf("\r FLUX: %f\n", reactor_flux());
        terminal_move(1, h);
        printf("\r > %s_\033[K", input_get_cmdline());
        terminal_move(0, 0);
        reactor_render();
        terminal_flush();
    }

    return 0;
}
