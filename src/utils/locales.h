//
// Created by nam on 24.10.2025.
//

#ifndef UPM_LOCALES_H
#define UPM_LOCALES_H

#include <libintl.h>
#include <locale.h>
#define _(STRING) gettext(STRING)

void init_locales();

char * get_locale_fmt(const char *fmt, ...);

#endif //UPM_LOCALES_H