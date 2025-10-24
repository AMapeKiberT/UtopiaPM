//
// Created by nam on 24.10.2025.
//

#include "locales.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void init_locales() {
    setlocale(LC_ALL, "");
    bindtextdomain("upm", "/usr/share/locale");
    textdomain("upm");
}

char * get_locale_fmt(const char *fmt, ...) {
    const char *localized_fmt = _(fmt);

    char *buffer = malloc(strlen(localized_fmt)+1);
    if (!buffer) return nullptr;

    va_list args;
    va_start(args, fmt);
    vsprintf(buffer, localized_fmt, args);
    va_end(args);

    return buffer;
}