// Included first on Windows (-include win/compat.h): the few POSIX calls Console uses, as Windows does them.
#pragma once
#ifdef _WIN32
#include <strings.h>
#include <unistd.h>
#include <sys/types.h>
#include <cstdlib>
#include <cstdio>
static inline int setenv(const char *n, const char *v, int over) { if (!over && getenv(n)) return 0; return _putenv_s(n, v); }
#endif
