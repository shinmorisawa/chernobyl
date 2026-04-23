#include "base.h"
#include "ctrl.h"
#include "input.h"
#include "reactor.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define MAX_TOKENS 16

extern bool is_running;
extern u64 tab;

extern Reactor reactor;

void ctrl_eval(const char* cmd) {
    char* copy = strndup(cmd, CMDLINE_MAX);
    char* tokens[MAX_TOKENS];

    tokens[0] = strtok(copy, " ");
    int i = 0;
    while (tokens[i] != NULL) {
        i++;
        tokens[i] = strtok(NULL, " ");
    }

    handler_root(i, tokens);

    free(copy);
}

void handler_root(int argc, char** tokens) {
    (void)argc;
    if (strcmp(tokens[0], "quit") == 0 || strcmp(tokens[0], "q") == 0) {
        is_running = false;
    }

    if (strcmp(tokens[0], "set") == 0 || strcmp(tokens[0], "s") == 0) {
        tokens++;
        argc--;
        handler_set(argc, tokens);
    }
}

void handler_set(int argc, char** tokens) {
    if (argc <= 1) return;
    if (strcmp(tokens[0], "tab") == 0 && argc >= 2) {
        tab = strtoull(tokens[1], NULL, 0);
    }

    if (strcmp(tokens[0], "rc") == 0) {
        tokens++;
        argc--;
        handler_reactor_core_set(argc, tokens);
    }
}

void handler_reactor_core_set(int argc, char** tokens) {
    int a = 0;
    int b = 0;
    if (sscanf(tokens[0], "r%d,%d", &a, &b) == 2 && argc >= 2) {
        a *= 2;
        b *= 2;
        if (reactor.core[b][a].type == RC_MAN) {
            reactor.core[b][a].target_rod_pos = 1.0 - (strtod(tokens[1], NULL) / 100.0);
        }
    }
}

void handler_get(int argc, char** tokens) {
    if (argc <= 1) return;
    (void)tokens;
}
