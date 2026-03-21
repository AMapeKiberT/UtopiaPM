//
// Created by amapekibert
//

#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "utils/init_dirs.h"
#include "utils/locales.h"
#include "utils/args.h"
#include <sys/stat.h>

#include "install/install.h"
#include "remove/remove.h"
#include "query/query.h"
#include "config/config.h"
#include "verification/verification.h"


int main(const int argc, char *argv[]) {
    init_locales();
    config_load(nullptr);
    const int init_res = init_dirs();
    if (init_res != 0) return init_res;

    Args args = create_args();
    const int parse_res = parse_args(argc, argv, &args);
    if (parse_res != 0) return parse_res;

    if (config_get()->debug) printf("S,I - %d\nR,d - %d\nQ - %d\n", args.install, args.remove, args.query);

    if (args.install) {
        install_func(&args);
        // TODO: insert the actual install function (self-explanatory)
    }

    if (args.update) {
        // update_func()
        // TODO: insert actual update function (update repository)
    }
    if (args.upgrade) {
        // upgrade_func()
        // TODO: insert actual upgrade function
        // TODO: (push packages that need updates for to the list of packages)
    }

    if (args.remove) {
        remove_func(&args);
        // TODO: insert the actual remove function
    }
    if (args.query) {
        query_func(&args);
        // query_func()
        // okay you get it
    }

    free(args.packages);
    return 0;
}