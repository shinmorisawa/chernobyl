#pragma once

void ctrl_eval(const char* cmd);
void handler_root(int argc, char** tokens);
void handler_set(int argc, char** tokens);
void handler_get(int argc, char** tokens);
void handler_reactor_core_set(int argc, char** tokens);
