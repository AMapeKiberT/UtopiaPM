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
    fprintf(stderr, "\x1b[36;1m%s\x1b[0m\n", _("Usage:"));
    fprintf(stderr, "\x1b[1m%s\x1b[0m\n\n", _("upm [install/remove/query] [options] <packages>"));
}

void print_help() {
    print_usage();
    fprintf(stderr,
        "\x1b[1m"
        "\t-S/-i/install/add\t\x1b[36m%s\x1b[39m\n"    // Install a package
        "\t-R/-d/remove/delete\t\x1b[36m%s\x1b[39m\n"  // Uninstall a package
        "\t-y/update\t\t\x1b[36m%s\x1b[39m\n"          // Update local repository
        "\t-u/upgrade\t\t\x1b[36m%s\x1b[39m\n"          // Perform a system upgrade
        "\t-Q/query\t\t\x1b[36m%s\x1b[39m\n"            // Query a package installed
        "\t-s\t\t\t\x1b[36m%s\x1b[39m\n"                // Only used with -Q; Query the repository instead
        "\t-c\t\t\t\x1b[36m%s\x1b[39m\n"                // Only used with -Q; Count packages
        "\t-i\t\t\t\x1b[36m%s\x1b[39m\n"                // Only used with -Q; Show package info
        "\t-w\t\t\t\x1b[36m%s\x1b[39m\n"                // Only used with -R; Remove with dependencies
        "\t-f\t\t\t\x1b[36m%s\x1b[39m\n"                // Only used with -R; Ignore dependencies
        "\t-h/help\t\t\t\x1b[36m%s\x1b[0m\n",          // Print this help message.

        _("Install a package"),
        _("Uninstall a package"),
        _("Update local repository"),
        _("Perform a system upgrade"),
        _("Query a package installed"),
        _("Only used with -Q; Query the repository instead"),
        _("Only used with -Q; Count packages"),
        _("Only used with -Q; Show package info"),
        _("Only used with -R; Remove with dependencies"),
        _("Only used with -R; Ignore dependencies"),
        _("Print this help message.")
);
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
        case 'i': args->install = true; return true;
        case 'y': args->update = true; return true;
        case 'u': args->upgrade = true; return true;
        case 'R':
        case 'd': args->remove = true; return true;
        case 'Q': args->query = true; return true;
        case 's': args->search = true; return true;
        case 'c': args->count = true; return true;
        case 'I': args->info = true; return true;
        case 'v': args->version = true; return true;
        case 'w': args->with_deps = true; return true;
        case 'f': args->ignore_deps = true; return true;
        case 'h': args->help = true; return true;
        default: return false;
    }
}

int parse_args(const int argc, char** argv, Args * args) {
    int errs = 0;
    if (argc < 2) {
        args->help = true;
    }
    args->packages = malloc(argc * sizeof(char*));

    for (int i = 1; i < argc; i++) {
        const char * arg = argv[i];

        if (match_arg(arg, "install") || match_arg(arg, "add")) {
            args->install = true;
        }
        else if (match_arg(arg, "remove") || match_arg(arg, "delete") || match_arg(arg, "rm") || match_arg(arg, "del")) {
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
                    char buf[256];
                    snprintf(buf, sizeof(buf), _("Error: unknown option -%c"), arg[j]);
                    fprintf(stderr, "\x1b[1;31m%s\x1b[0m\n", buf);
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
        return 2;
    }

    if ((args->install && args->query) ||
        (args->install && args->search) ||
        (args->query && args->remove) ||
        (args->remove && args->search) ||
        (args->query && args->upgrade)) {

        fprintf(stderr, "\x1b[1;31m%s\x1b[0m\n\n", _("Error: bad arguments"));
        fprintf(stderr, "%s\n", _("Prohibited combinations:"));
        fprintf(stderr, "\x1b[31m%s\x1b[0m\n",
                _("install + query\ninstall + search\nquery + remove\nremove + search\nquery + upgrade"));
        fprintf(stderr, "\x1b[1m%s\x1b[0m\n", _("Use --help or -h for more information"));
        return 1;
    }

    if (errs > 0) {
        return 1;
    }

    return 0;
}