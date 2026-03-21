#include "locales.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void init_locales(void) {
    setlocale(LC_ALL, "");
    bindtextdomain("upm", "/usr/share/locale");
    textdomain("upm");
}

/* Returns heap-allocated formatted+localized string.
 * Caller is responsible for free().                  */
char *get_locale_fmt(const char *fmt, ...) {
    const char *lfmt = _(fmt);

    va_list args;
    va_start(args, fmt);
    int needed = vsnprintf(NULL, 0, lfmt, args);
    va_end(args);

    if (needed < 0) return nullptr;

    char *buf = malloc((size_t)needed + 1);
    if (!buf) return nullptr;

    va_start(args, fmt);
    vsnprintf(buf, (size_t)needed + 1, lfmt, args);
    va_end(args);

    return buf;
}
