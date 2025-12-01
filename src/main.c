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
#include "verification/verification.h"


int main(const int argc, char *argv[]) {
    init_locales();
    const int init_res = init_dirs();
    if (init_res != 0) return init_res;

    Args args = create_args();
    const int parse_res = parse_args(argc, argv, &args);
    if (parse_res != 0) return parse_res;

    printf("S,I - %d\nR,d - %d\nQ - %d\n", args.install, args.remove, args.query);

    if (args.install) {
        int gpg_result = verify_gpg("../packages/uwufetch.tar.zst", "../packages/uwufetch.tar.zst.asc");
        if (gpg_result == 0) {
            printf("\x1b[1;37m%s\x1b[0m\n", _("Signature is valid"));
        } else {
            printf("\x1b[1;31m%s\x1b[0m\n", _("Error: Signature isn't valid"));
        }

        int hash_result = verify_hash("../packages/uwufetch.tar.zst", "../packages/uwufetch.tar.zst.blake2b512");
        if (hash_result == 0) {
            printf("\x1b[1;37m%s\x1b[0m\n", _("Hash is valid"));
        } else {
            printf("\x1b[1;31m%s\x1b[0m\n", _("Error: Hash isn't valid"));
        }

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
        // remove_func()
        // TODO: insert the actual remove function
    }
    if (args.query) {
        // query_func()
        // okay you get it
    }

    free(args.packages);
    return 0;
}