//
// Created by nam on 24.10.2025.
//

#ifndef UPM_ARGS_H
#define UPM_ARGS_H

typedef struct {
    bool install; // -S, install, --install, -I, --add, add, i
    bool remove; // -R, -d, delete, remove, --remove, --delete
    bool with_deps; // -w (remove modifier)
    bool ignore_deps; // -f (remove modifier)
    bool update; // -y, update, --update
    bool upgrade; // -u, upgrade, --upgrade
    bool query; // -Q, query, --query
    bool search; // -s (query modifier)
    bool count; // -c (query modifier)
    bool info; // -i (query modifier)
    bool version; // -v, --version
    bool help;
    char ** packages;
    int packages_count;
} Args;

Args create_args();

int parse_args(int argc, char** argv, Args * args);

#endif //UPM_ARGS_H