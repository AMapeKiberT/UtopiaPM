//
// Created by amapekibert on 11/8/25.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
#include "yyjson.h"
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

static int ensure_dir_recursive(const char* path, mode_t mode) {
    char tmp[PATH_MAX];
    size_t len = strlen(path);
    if (len >= sizeof(tmp)) {
        return 1;
    }
    strcpy(tmp, path);
    if (tmp[len - 1] == '/') {
        tmp[len - 1] = '\0';
    }
    for (char* p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, mode) != 0 && errno != EEXIST) {
                *p = '/';
                return 1;
            }
            *p = '/';
        }
    }
    if (mkdir(tmp, mode) != 0 && errno != EEXIST) {
        return 1;
    }
    return 0;
}

static int copy_file_with_mode(const char* src, const char* dst, mode_t mode) {
    int in_fd = open(src, O_RDONLY);
    if (in_fd < 0) {
        return 1;
    }
    int out_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, mode & 07777);
    if (out_fd < 0) {
        close(in_fd);
        return 1;
    }

    char buf[8192];
    ssize_t bytes;
    while ((bytes = read(in_fd, buf, sizeof(buf))) > 0) {
        ssize_t written = 0;
        while (written < bytes) {
            ssize_t res = write(out_fd, buf + written, bytes - written);
            if (res <= 0) {
                close(in_fd);
                close(out_fd);
                return 1;
            }
            written += res;
        }
    }
    if (bytes < 0) {
        close(in_fd);
        close(out_fd);
        return 1;
    }

    fchmod(out_fd, mode & 07777);
    close(in_fd);
    close(out_fd);
    return 0;
}

typedef struct {
    char** items;
    size_t count;
    size_t cap;
} StringList;

static const char* normalize_root_path(const char* path) {
    if (!path || path[0] == '\0') {
        return path;
    }
    while (path[0] == '/' && path[1] == '/') {
        path++;
    }
    return path;
}

static int string_list_push(StringList* list, const char* value) {
    if (!list || !value) {
        return 1;
    }
    value = normalize_root_path(value);
    if (list->count == list->cap) {
        size_t new_cap = list->cap == 0 ? 32 : list->cap * 2;
        char** new_items = realloc(list->items, new_cap * sizeof(char*));
        if (!new_items) {
            return 1;
        }
        list->items = new_items;
        list->cap = new_cap;
    }
    list->items[list->count++] = strdup(value);
    return 0;
}

static void string_list_free(StringList* list) {
    if (!list) {
        return;
    }
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i]);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->cap = 0;
}

static int copy_tree_and_record(const char* src, const char* dst, StringList* record) {
    struct stat st;
    if (lstat(src, &st) != 0) {
        return 1;
    }

    if (S_ISDIR(st.st_mode)) {
        if (mkdir(dst, st.st_mode & 07777) != 0 && errno != EEXIST) {
            return 1;
        }
        DIR* dir = opendir(src);
        if (!dir) {
            return 1;
        }
        struct dirent* entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }
            char child_src[PATH_MAX];
            char child_dst[PATH_MAX];
            snprintf(child_src, sizeof(child_src), "%s/%s", src, entry->d_name);
            if (strcmp(dst, "/") == 0) {
                snprintf(child_dst, sizeof(child_dst), "/%s", entry->d_name);
            } else {
                snprintf(child_dst, sizeof(child_dst), "%s/%s", dst, entry->d_name);
            }
            if (copy_tree_and_record(child_src, child_dst, record) != 0) {
                closedir(dir);
                return 1;
            }
        }
        closedir(dir);
        return 0;
    }

    if (S_ISLNK(st.st_mode)) {
        char link_target[PATH_MAX];
        ssize_t len = readlink(src, link_target, sizeof(link_target) - 1);
        if (len < 0) {
            return 1;
        }
        link_target[len] = '\0';
        unlink(dst);
        if (symlink(link_target, dst) != 0) {
            return 1;
        }
        return string_list_push(record, dst);
    }

    if (S_ISREG(st.st_mode)) {
        if (copy_file_with_mode(src, dst, st.st_mode) != 0) {
            return 1;
        }
        return string_list_push(record, dst);
    }

    return 0;
}

static int remove_path_recursive(const char* path) {
    struct stat st;
    if (lstat(path, &st) != 0) {
        return 0;
    }

    if (S_ISDIR(st.st_mode)) {
        DIR* dir = opendir(path);
        if (!dir) {
            return 1;
        }
        struct dirent* entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }
            char child_path[PATH_MAX];
            snprintf(child_path, sizeof(child_path), "%s/%s", path, entry->d_name);
            if (remove_path_recursive(child_path) != 0) {
                closedir(dir);
                return 1;
            }
        }
        closedir(dir);
        return rmdir(path) == 0 ? 0 : 1;
    }

    return unlink(path) == 0 ? 0 : 1;
}

static int write_install_db(const char* package_name, const char* package_version, const char* pkgdir) {
    const char* home = getenv("HOME");
    bool is_root = (geteuid() == 0);

    char db_root[PATH_MAX];
    if (is_root) {
        snprintf(db_root, sizeof(db_root), "/var/lib/upm/installed");
    } else {
        if (!home) {
            fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to get home directory."));
            return 1;
        }
        snprintf(db_root, sizeof(db_root), "%s/.cache/upm/installed", home);
    }

    if (ensure_dir_recursive(db_root, 0755) != 0) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s (%s)\n",
                _("==> Error: Failed to create database directory:"), db_root, strerror(errno));
        return 1;
    }

    char package_dir[PATH_MAX];
    snprintf(package_dir, sizeof(package_dir), "%s/%s", db_root, package_name);
    if (ensure_dir_recursive(package_dir, 0755) != 0) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s (%s)\n",
                _("==> Error: Failed to create package directory:"), package_dir, strerror(errno));
        return 1;
    }

    StringList files = {0};
    int copy_res = copy_tree_and_record(pkgdir, "/", &files);
    if (copy_res != 0) {
        string_list_free(&files);
        return 1;
    }

    yyjson_mut_doc* doc = yyjson_mut_doc_new(NULL);
    yyjson_mut_val* root = yyjson_mut_obj(doc);
    yyjson_mut_doc_set_root(doc, root);

    if (package_name) {
        yyjson_mut_obj_add_str(doc, root, "name", package_name);
    }
    if (package_version) {
        yyjson_mut_obj_add_str(doc, root, "version", package_version);
    }

    yyjson_mut_val* files_arr = yyjson_mut_arr(doc);
    for (size_t i = 0; i < files.count; i++) {
        yyjson_mut_arr_add_str(doc, files_arr, files.items[i]);
    }
    yyjson_mut_obj_add_val(doc, root, "files", files_arr);

    char manifest_path[PATH_MAX];
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", package_dir);
    yyjson_write_err err;
    if (!yyjson_mut_write_file(manifest_path, doc, YYJSON_WRITE_PRETTY, NULL, &err)) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s (%s)\n",
                _("==> Error: Failed to write package manifest:"), manifest_path,
                err.msg ? err.msg : _("unknown error"));
        yyjson_mut_doc_free(doc);
        string_list_free(&files);
        return 1;
    }

    yyjson_mut_doc_free(doc);
    string_list_free(&files);
    return 0;
}

int perform_install(const char** install_cmds, size_t cmd_count, const char* dest, const char* package_name, const char* package_version) {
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
    char *dir_name = mkdtemp(template);
    if (!dir_name) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to create pkgdir."));
        free(template);
        free(current_dir);
        return 1;
    }
    setenv("pkgdir", dir_name, 1);
    printf(_("-> Changing directory to %s..."), dest);
    if (chdir(dest) != 0) {
        fprintf(stderr, "\x1b[31;1m");
        printf(_("==> Error: Failed to change directory to %s"), dest);
        printf("\x1b[0m\n");
        free(template);
        free(current_dir);
        return 1;
    }
    printf("\n%s\n", _("-> Running install commands..."));
    for (size_t i = 0; i < cmd_count; i++) {
        const int result = system(install_cmds[i]);
        if (result != 0) {
            free(template);
            if (current_dir) {
                chdir(current_dir);
            }
            free(current_dir);
            return 1;
        }
    }

    printf("\x1b[1;32m%s\x1b[0m\n", _("-> Copying files into / ..."));
    if (write_install_db(package_name, package_version, dir_name) != 0) {
        free(template);
        if (current_dir) {
            chdir(current_dir);
        }
        free(current_dir);
        return 1;
    }

    remove_path_recursive(dir_name);
    free(template);
    if (current_dir) {
        chdir(current_dir);
    }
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

            const auto install_cmds = (const char**)parse_result.ubuild.install;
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
                const char* pkg_name = parse_result.ubuild.name ? parse_result.ubuild.name : "package";
                const char* pkg_version = parse_result.ubuild.version;
                int install_res = perform_install(install_cmds, install_cmd_count, dest_path, pkg_name, pkg_version);
                if (install_res != 0) {
                    free(absolute_path);
                    free(filename);
                    ubuild_free(&parse_result.ubuild);
                    return install_res;
                }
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
