#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "utils/init_dirs.h"
#include "utils/locales.h"
#include "utils/args.h"

int main(int argc, char **argv) {
    const int init_res = init_dirs();
    if (init_res != 0) return init_res;

}
