#include "ctrl.h"
#include "input.h"
#include "terminal.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_TOKENS 16

extern bool is_running;

void ctrl_eval(const char* cmd) {
    char* copy = strndup(cmd, CMDLINE_MAX);
    char* tokens[MAX_TOKENS];

    tokens[0] = strtok(copy, " ");
    int i = 0;
    while (tokens[i] != NULL) {
        i++;
        tokens[i] = strtok(NULL, " ");
    }

    terminal_move(1, 1);
    for (int j = 0; j < i; j++) {
        printf("\"%s\",", tokens[j]);
    }

    printf("\033[K\n");

    free(copy);
}
