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

void print_usage() {
    fprintf(stderr, "\x1b[36;1mUsage:\x1b[0m\n");
    fprintf(stderr, "\x1b[1mupm [install/remove/query] [options] <packages>\n\n");
}

void print_help() {
    print_usage();
    fprintf(stderr,
        "\x1b[1m"
        "\t-S/-I/install/add\t\x1b[36mInstall a package\x1b[39m\n"
        "\t-R/-d/remove/delete\t\x1b[36mUninstall a package\x1b[39m\n"
        "\t-y/update\t\t\x1b[36mUpdate local repository\x1b[39m\n"
        "\t-u/upgrade\t\t\x1b[36mPerform a system upgrade\x1b[39m\n"
        "\t-Q/query\t\t\x1b[36mQuery a package installed\x1b[39m\n"
        "\t-s\t\t\t\x1b[36mOnly used with -Q; Query the repository instead\x1b[39m\n"
        "\t-c\t\t\t\x1b[36mOnly used with -Q; Count packages\x1b[39m\n"
        "\t-i\t\t\t\x1b[36mOnly used with -Q; Show package info\x1b[39m\n"
        "\t-w\t\t\t\x1b[36mOnly used with -R; Remove with dependencies\x1b[39m\n"
        "\t-f\t\t\t\x1b[36mOnly used with -R; Ignore dependencies\x1b[39m\n"
        "\t-h/help\t\t\t\x1b[36mPrint this help message.\x1b[0m\n");
}

static const char* normalize_arg(const char* arg) {
    if (arg[0] == '-') {
        if (arg[1] == '-') {
            return arg + 2;
        }
        return arg + 1;
    }
    return arg;
}

static bool match_arg(const char* arg, const char* name) {
    const char* normalized = normalize_arg(arg);
    return strcmp(normalized, name) == 0;
}

static bool parse_short_args(char flag, Args* args) {
    switch (flag) {
        case 'S':
        case 'a':
        case 'I': args->install = true; return true;
        case 'y': args->update = true; return true;
        case 'u': args->upgrade = true; return true;
        case 'R':
        case 'd': args->remove = true; return true;
        case 'Q': args->query = true; return true;
        case 's': args->search = true; return true;
        case 'c': args->count = true; return true;
        case 'i': args->info = true; return true;
        case 'v': args->version = true; return true;
        case 'w': args->with_deps = true; return true;
        case 'f': args->ignore_deps = true; return true;
        case 'h': args->help = true; return true;
        default: return false;
    }
}

int parse_args(const int argc, char** argv, Args * args) {
    int errs = 0;
    args->packages = malloc(argc * sizeof(char*));

    for (int i = 1; i < argc; i++) {
        const char * arg = argv[i];

        if (match_arg(arg, "install") || match_arg(arg, "add")) {
            args->install = true;
        }
        else if (match_arg(arg, "remove") || match_arg(arg, "delete")) {
            args->remove = true;
        }
        else if (match_arg(arg, "update")) {
            args->update = true;
        }
        else if (match_arg(arg, "upgrade")) {
            args->upgrade = true;
        }
        else if (match_arg(arg, "query")) {
            args->query = true;
        }
        else if (match_arg(arg, "help")) {
            args->help = true;
        }
        else if (arg[0] == '-' && arg[1] != '-') {
            for (int j = 1; j < strlen(arg); j++) {
                if (!parse_short_args(arg[j], args)) {
                    errs++;
                    char * err_format = get_locale_fmt("\x1b[1;31mError:\x1b[39m unknown option -%c\x1b[0m\n", arg[j]);
                    fprintf(stderr, "%s", err_format);
                    free(err_format);
                }
            }
        }
        else if (strlen(arg) == 1) {
            if (!parse_short_args(arg[0], args)) {
                args->packages[args->packages_count++] = argv[i];
            }
        }
        else {
            args->packages[args->packages_count++] = argv[i];
        }
    }

    if (args->help) {
        print_help();
        return 0;
    }

    if ((args->install && args->query) ||
        (args->install && args->search) ||
        (args->query && args->remove) ||
        (args->remove && args->search) ||
        (args->query && args->upgrade)) {
        fprintf(stderr, "\x1b[1;31mError: \x1b[39;1mbad arguments\n\n");
        fprintf(stderr, "Prohibited combinations:\n");
        fprintf(stderr, "\x1b[31minstall + query\ninstall + search\nquery + remove\nremove + search\nquery + upgrade\x1b[0m\n");
        fprintf(stderr, "\x1b[1mUse help or -h for more information\x1b[0m\n");
        return 1;
    }

    if (errs > 0) {
        return 1;
    }

    return 0;
}