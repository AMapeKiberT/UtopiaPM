//
// Created by amapekibert on 11/8/25.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <stdbool.h>
#include "../download/download.h"
#include "../archive/decompress.h"
#include "../json/parse_ubuild.h"
#include "../utils/args.h"
#include "../utils/locales.h"

static char* get_filename(const char* path) {
    const char* last_slash = strrchr(path, '/');
    if (last_slash == NULL) {
        return strdup(path);
    }
    return strdup(last_slash + 1);
}

static bool ends_with(const char* str, const char* suffix) {
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    if (suffix_len > str_len) {
        return false;
    }
    return strcmp(str + str_len - suffix_len, suffix) == 0;
}

static char* get_absolute_path(const char* path) {
    char* abs_path = realpath(path, NULL);
    if (!abs_path) {
        abs_path = malloc(PATH_MAX);
        if (abs_path != NULL) {
            if (getcwd(abs_path, PATH_MAX) != NULL) {
                strcat(abs_path, "/");
                strcat(abs_path, path);
            }
        }
    }
    return abs_path;
}

static char* get_extension(const char* path) {
    const char* dot = strrchr(path, '.');
    if (!dot) {
        return strdup("");
    }
    return strdup(dot);
}

bool print_pre_install_info(const Ubuild* ubuild_array, size_t count) {
    printf("\x1b[1;32m");
    printf(_("Packages (%zu)"), count);
    printf("\x1b[0m\n");
    for (size_t i = 0; i < count; i++) {
        printf("%s/%s\n", ubuild_array[i].repository, ubuild_array[i].name);
    }
    printf("%s \x1b[0m", _("Proceed? [Y/n]"));
    fflush(stdout);

    char answer[256];
    if (fgets(answer, sizeof(answer), stdin) == NULL) {
        return false;
    }

    answer[strcspn(answer, "\n")] = 0;

    if (answer[0] == '\0') {
        return true;
    }

    char first_char = tolower(answer[0]);
    if (first_char == 'y') {
        return true;
    } else if (first_char == 'n') {
        return false;
    }

    return true;
}

int perform_install(const char** install_cmds, size_t cmd_count, const char* dest) {
    char* current_dir = getcwd(NULL, 0);
    printf("\x1b[1;32m%s\x1b[0m\n", _("-> Performing install..."));
    printf("\x1b[1;32m");
    printf("%s\n", _("-> Creating pkgdir..."));
    const char* username_c = getenv("USER");
    if (username_c == NULL) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("Error: Failed to get username."));
    }
    char *template = malloc(100);
    if (strcmp(username_c, "root") == 0) {
        sprintf(template, "/tmp/temp_pkgdir.XXXXXX");
    } else {
        sprintf(template, "/home/%s/.cache/upm/temp_pkgdir.XXXXXX", username_c);
    }
    const char *dir_name = mkdtemp(template);
    setenv("pkgdir",dir_name,1);
    free(template);
    printf(_("-> Changing directory to %s..."), dest);
    if (chdir(dest) != 0) {
        fprintf(stderr, "\x1b[31;1m");
        printf(_("==> Error: Failed to change directory to %s"), dest);
        printf("\x1b[0m\n");
        free(current_dir);
        return 1;
    }
    // return 1;
    printf("\n%s\n", _("-> Running install commands..."));
    for (size_t i = 0; i < cmd_count; i++) {
        // printf("%s\n", install_cmds[i]);
        const int result = system(install_cmds[i]);
        if (result != 0) {
            // ABORT ALL!!!
        }
    }


    // int del_res = rmdir(dir_name);
    free(current_dir);
    return 0;
}

int perform_build(const char** build_cmds, size_t cmd_count, const char* dest) {
    char* current_dir = getcwd(nullptr, 0);
    printf("\x1b[1;32m%s\x1b[0m\n", _("-> Performing build..."));
    printf("\x1b[1;34m");
    printf(_("-> Changing directory to %s..."), dest);
    printf("\x1b[0m\n");
    if (chdir(dest) != 0) {
        fprintf(stderr, "\x1b[31;1m");
        printf(_("==> Error: Failed to change directory to %s"), dest);
        printf("\x1b[0m\n");
        free(current_dir);
        return 1;
    }
    for (size_t i = 0; i < cmd_count; i++) {
        int result = system(build_cmds[i]);
        if (result != 0) {
            fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to execute command"));
            free(current_dir);
            return 1;
        }
    }
    if (chdir(current_dir) != 0) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to change to original directory"));
        free(current_dir);
        return 1;
    }
    free(current_dir);
    return 0;
}

int install_func(Args* args) {
    if (args->packages_count < 1) {
        fprintf(stderr, "\x1b[1;33m%s\x1b[0m\n", _("-> No work to do."));
    }
    for (int pkg_idx = 0; pkg_idx < args->packages_count; pkg_idx++) {
        const char* package = args->packages[pkg_idx];

        char* ext = get_extension(package);
        if (strcmp(ext, ".zst") == 0 && ends_with(package, ".tar.zst")) {
            free(ext);

            char* absolute_path = get_absolute_path(package);
            const char* username_c = getenv("USER");
            if (username_c == NULL) {
                fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to get username."));
            }

            char* filename = get_filename(absolute_path);

            char dest_path[PATH_MAX];
            if (strcmp(username_c, "root") == 0) {
                snprintf(dest_path, sizeof(dest_path), "/tmp/%s", filename);
            } else {
                snprintf(dest_path, sizeof(dest_path), "/home/%s/.cache/upm/%s", username_c, filename);
            }

            int res_decompress = decompress(absolute_path, filename, dest_path);
            if (res_decompress != 0) {
                free(absolute_path);
                free(filename);
                return res_decompress;
            }

            ParseResult parse_result = parse_ubuild(dest_path);
            if (parse_result.status != 0) {
                free(absolute_path);
                free(filename);
                return parse_result.status;
            }

            const auto install_cmds = (const char **) parse_result.ubuild.install;
            const size_t install_cmd_count = parse_result.ubuild.install_count;

            bool agreement = print_pre_install_info(&parse_result.ubuild, 1);
            if (!agreement) {
                free(absolute_path);
                free(filename);
                ubuild_free(&parse_result.ubuild);
                return 2;
            }

            if (strcmp(parse_result.ubuild.type, "compile") == 0) {
                int res = perform_build((const char**)parse_result.ubuild.build, parse_result.ubuild.build_count, dest_path);
                if (res != 0) {
                    free(absolute_path);
                    free(filename);
                    ubuild_free(&parse_result.ubuild);
                    return res;
                }
                perform_install(install_cmds, install_cmd_count, dest_path);
            }

            free(absolute_path);
            free(filename);
            ubuild_free(&parse_result.ubuild);
        } else {
            free(ext);
        }
    }

    return 0;
}