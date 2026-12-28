// Windows stand-in for <dlfcn.h>: LCD.emu is built into the program, so "loading the core" hands out its own functions (core_link.cpp).
#pragma once
#define RTLD_NOW 2
#define RTLD_LOCAL 0
void *dlopen(const char *file, int mode);
void *dlsym(void *handle, const char *name);
int dlclose(void *handle);
char *dlerror(void);
