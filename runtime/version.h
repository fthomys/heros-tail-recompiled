#ifndef HT_VERSION_H
#define HT_VERSION_H

#include <stddef.h>

extern const char version_project[];

/* "Windows x86_64 - Europe - Build: 0b793c0 - 2026-12-25 00:30 UTC", for the log. */
void version_build_line(char *out, size_t size);

#endif
