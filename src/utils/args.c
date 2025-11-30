//
// Created by nam on 24.10.2025.
//

#include "args.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "locales.h"

Args create_args() {
    const Args args = {
        .install = false,
        .remove = false,
        .update = false,
        .upgrade = false,
        .query = false,
        .search = false,
        .count = false,
        .info = false,
        .version = false,
        .packages = NULL,
        .packages_count = 0
    };
    return args;
}

int parse_args(const int argc, char** argv, Args * args) {
    int errs = 0;
    args->packages = malloc(argc * sizeof(char*));
    for (int i = 1; i < argc; i++) {
        const char * arg = argv[i];
        if (strcmp(arg, "install") == 0 ||
        strcmp(arg, "--install") == 0 ||
        strcmp(arg, "add") == 0 ||
        strcmp(arg, "--add") == 0 ||
        strcmp(arg, "i") == 0) {
            args->install = true;
        }
        else if (strcmp(arg,"remove") == 0 ||
        strcmp(arg, "--remove") == 0 ||
        strcmp(arg, "delete") == 0 ||
        strcmp(arg, "--delete") == 0) {
            args->remove = true;
        }
        else if (strcmp(arg, "update") == 0 ||
        strcmp(arg, "--update") == 0) {
            args->update = true;
        }
        else if (strcmp(arg, "upgrade") == 0 ||
        strcmp(arg, "--upgrade") == 0) {
            args->upgrade = true;
        }
        else if (strcmp(arg, "query") == 0 ||
        strcmp(arg, "--query") == 0) {
            args->query = true;
        }
        else if (arg[0] == '-' && arg[1] != '-') {
            for (int j = 1; j < strlen(arg); j++) {
                switch (arg[j]) {
                    case 'S':
                    case 'I': args->install = true; break;
                    case 'y': args->update = true; break;
                    case 'u': args->upgrade = true; break;
                    case 'R':
                    case 'd': args->remove = true; break;
                    case 'Q': args->query = true; break;
                    case 's': args->search = true; break;
                    case 'c': args->count = true; break;
                    case 'i': args->info = true; break;
                    case 'v': args->version = true; break;
                    default:
                        errs++;
                        char * err_format = get_locale_fmt("\x1b[1;31mError:\x1b[39m unknown option -%c\x1b[0m\n", arg[j]);
                        fprintf(stderr, "%s", err_format);
                        free(err_format);
                        break;
                }
            }
        } else {
            args->packages[args->packages_count++] = argv[i];
        }
    }
    if (errs > 0) {
        return 1;
    }
    return 0;
}
