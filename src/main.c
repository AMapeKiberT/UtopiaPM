#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "utils/init_dirs.h"
#include "utils/locales.h"
#include "utils/args.h"

int main(const int argc, char **argv) {
    init_locales();
    const int init_res = init_dirs();
    if (init_res != 0) return init_res;
    Args args = create_args();
    const int parse_res = parse_args(argc, argv, &args);
    if (parse_res != 0) return parse_res;
    printf("S,I - %d\nR,d - %d\nQ - %d\n", args.install, args.remove, args.query);
    free(args.packages);
    return 0;
}
