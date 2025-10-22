#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <libintl.h>
#include <locale.h>
#include "utils/init_dirs.h"
#define _(STRING) gettext(STRING)


int main(int argc, char **argv) {
    // locale stuff
    setlocale(LC_ALL, "");
    bindtextdomain("upm", "../locale"); // TODO: change it to /usr/share/locale/ when the move script will work
    textdomain("upm");

    const int init_res = init_dirs();
    if (init_res != 0) {
        return init_res;
    }
}
