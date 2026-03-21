//
// Created by amapekibert on 11/8/25.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
#include <pwd.h>
#include "yyjson.h"
#include "../download/download.h"
#include "../archive/decompress.h"
#include "../json/parse_ubuild.h"
#include "../utils/args.h"
#include "../utils/locales.h"
#include "../utils/upm_compat.h"
#include "../sandbox/sandbox.h"
#include "../config/config.h"

/* /pkg/<n>@<ver>  for root
 * ~/pkg/<n>@<ver> for user  */
static void get_pkg_path(char *out, size_t out_size,
                         const char *name, const char *version) {
    const char *ver = version ? version : "unknown";
    if (geteuid() == 0) {
        snprintf(out, out_size, "/pkg/%s@%s", name, ver);
    } else {
        const char *home = getenv("HOME");
        if (!home) {
            struct passwd *pw = getpwuid(getuid());
            home = pw ? pw->pw_dir : "/tmp";
        }
        snprintf(out, out_size, "%s/pkg/%s@%s", home, name, ver);
    }
}

static char *get_filename(const char *path) {
    const char *last_slash = strrchr(path, '/');
    if (!last_slash) return strdup(path);
    return strdup(last_slash + 1);
}

static bool ends_with(const char *str, const char *suffix) {
    size_t str_len    = strlen(str);
    size_t suffix_len = strlen(suffix);
    if (suffix_len > str_len) return false;
    return strcmp(str + str_len - suffix_len, suffix) == 0;
}

static char *get_absolute_path(const char *path) {
    char *abs_path = realpath(path, nullptr);
    if (!abs_path) {
        abs_path = malloc(PATH_MAX);
        if (abs_path && getcwd(abs_path, PATH_MAX)) {
            strcat(abs_path, "/");
            strcat(abs_path, path);
        }
    }
    return abs_path;
}

static char *get_extension(const char *path) {
    const char *dot = strrchr(path, '.');
    if (!dot) return strdup("");
    return strdup(dot);
}

bool print_pre_install_info(const Ubuild *ubuild_array, size_t count) {
    printf("\x1b[1;32m");
    printf(_("Packages (%zu)"), count);
    printf("\x1b[0m\n");
    for (size_t i = 0; i < count; i++)
        printf("%s/%s\n", ubuild_array[i].repository, ubuild_array[i].name);
    printf("%s \x1b[0m", _("Proceed? [Y/n]"));
    fflush(stdout);

    char answer[256];
    if (!fgets(answer, sizeof(answer), stdin)) return false;
    answer[strcspn(answer, "\n")] = 0;
    if (answer[0] == '\0') return true;
    return tolower(answer[0]) != 'n';
}

static int ensure_dir_recursive(const char *path, mode_t mode) {
    char tmp[PATH_MAX];
    size_t len = strlen(path);
    if (len >= sizeof(tmp)) return 1;
    strcpy(tmp, path);
    if (tmp[len - 1] == '/') tmp[len - 1] = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, mode) != 0 && errno != EEXIST) { *p = '/'; return 1; }
            *p = '/';
        }
    }
    if (mkdir(tmp, mode) != 0 && errno != EEXIST) return 1;
    return 0;
}


typedef struct {
    char **items;
    size_t count;
    size_t cap;
} StringList;

static const char *normalize_root_path(const char *path) {
    if (!path || path[0] == '\0') return path;
    while (path[0] == '/' && path[1] == '/') path++;
    return path;
}

static int string_list_push(StringList *list, const char *value) {
    if (!list || !value) return 1;
    value = normalize_root_path(value);
    if (list->count == list->cap) {
        size_t new_cap = list->cap == 0 ? 32 : list->cap * 2;
        char **new_items = realloc(list->items, new_cap * sizeof(char *));
        if (!new_items) return 1;
        list->items = new_items;
        list->cap   = new_cap;
    }
    list->items[list->count++] = strdup(value);
    return 0;
}

static void string_list_free(StringList *list) {
    if (!list) return;
    for (size_t i = 0; i < list->count; i++) free(list->items[i]);
    free(list->items);
    list->items = nullptr;
    list->count = 0;
    list->cap   = 0;
}


static int remove_path_recursive(const char *path) {
    struct stat st;
    if (lstat(path, &st) != 0) return 0;
    if (S_ISDIR(st.st_mode)) {
        DIR *dir = opendir(path);
        if (!dir) return 1;
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr) {
            if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
            char child_path[PATH_MAX];
            snprintf(child_path, sizeof(child_path), "%s/%s", path, entry->d_name);
            if (remove_path_recursive(child_path) != 0) { closedir(dir); return 1; }
        }
        closedir(dir);
        return rmdir(path) == 0 ? 0 : 1;
    }
    return unlink(path) == 0 ? 0 : 1;
}

/* Walk pkg_path recursively and record all file paths */
static int walk_and_record(const char *base, const char *cur, StringList *list) {
    struct stat st;
    if (lstat(cur, &st) != 0) return 0;
    if (S_ISDIR(st.st_mode)) {
        DIR *dir = opendir(cur);
        if (!dir) return 1;
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr) {
            if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
            char child[PATH_MAX];
            snprintf(child, sizeof(child), "%s/%s", cur, entry->d_name);
            if (walk_and_record(base, child, list) != 0) { closedir(dir); return 1; }
        }
        closedir(dir);
        return 0;
    }
    return string_list_push(list, cur);
}

/* Link all binaries from pkg_path/usr/bin/ into ~/.local/bin/name@version */
static void get_local_bin(char *out, size_t out_size) {
    if (geteuid() == 0) {
        snprintf(out, out_size, "/usr/local/bin");
    } else {
        const char *home = getenv("HOME");
        if (!home) { out[0] = '\0'; return; }
        snprintf(out, out_size, "%s/.local/bin", home);
    }
}

static void link_binaries(const char *pkg_path,
                          const char *pkg_name, const char *pkg_version) {
    char bin_dir[PATH_MAX];
    snprintf(bin_dir, sizeof(bin_dir), "%s/usr/bin", pkg_path);

    struct stat st;
    if (stat(bin_dir, &st) != 0 || !S_ISDIR(st.st_mode)) return;

    char local_bin[PATH_MAX];
    get_local_bin(local_bin, sizeof(local_bin));
    if (local_bin[0] == '\0') return;
    ensure_dir_recursive(local_bin, 0755);

    DIR *dir = opendir(bin_dir);
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;

        char bin_path[PATH_MAX], wrapper_path[PATH_MAX];
        snprintf(bin_path,     sizeof(bin_path),     "%s/%s", bin_dir, entry->d_name);
        snprintf(wrapper_path, sizeof(wrapper_path), "%s/%s@%s", local_bin, entry->d_name, pkg_version);

        unlink(wrapper_path);
        FILE *f = fopen(wrapper_path, "w");
        if (!f) continue;

        char pkg_usr[PATH_MAX];
        snprintf(pkg_usr, sizeof(pkg_usr), "%s/usr", pkg_path);

        fprintf(f, "#!/bin/sh\n");
        fprintf(f, "PKG='%s'\n", pkg_path);
        fprintf(f, "mkdir -p \"$PKG/.config\" \"$PKG/.local/share\" \"$PKG/.cache\"\n");
        fprintf(f, "exec bwrap \\\n");
        fprintf(f, "  --ro-bind /usr /usr \\\n");
        fprintf(f, "  --symlink usr/bin /bin \\\n");
        fprintf(f, "  --symlink usr/lib /lib \\\n");
        fprintf(f, "  --ro-bind /sys /sys \\\n");
        fprintf(f, "  --ro-bind /etc /etc \\\n");
        fprintf(f, "  --ro-bind /run /run \\\n");
        fprintf(f, "  --dev /dev \\\n");
        fprintf(f, "  --proc /proc \\\n");
        fprintf(f, "  --tmpfs /tmp \\\n");
        fprintf(f, "  --tmpfs \"$HOME\" \\\n");
        fprintf(f, "  --ro-bind '%s' '%s' \\\n", pkg_usr, pkg_usr);
        fprintf(f, "  --bind \"$PKG/.config\" \"$HOME/.config\" \\\n");
        fprintf(f, "  --bind \"$PKG/.local/share\" \"$HOME/.local/share\" \\\n");
        fprintf(f, "  --bind \"$PKG/.cache\" \"$HOME/.cache\" \\\n");
        fprintf(f, "  --setenv HOME \"$HOME\" \\\n");
        fprintf(f, "  --setenv SHELL \"${SHELL:-/bin/sh}\" \\\n");
        fprintf(f, "  --setenv PATH \"${PATH}\" \\\n");
        fprintf(f, "  --setenv TERM \"${TERM:-xterm}\" \\\n");
        fprintf(f, "  --setenv LANG \"${LANG:-en_US.UTF-8}\" \\\n");
        fprintf(f, "  --setenv XDG_RUNTIME_DIR \"${XDG_RUNTIME_DIR:-/tmp}\" \\\n");
        fprintf(f, "  --setenv DISPLAY \"${DISPLAY:-}\" \\\n");
        fprintf(f, "  --setenv WAYLAND_DISPLAY \"${WAYLAND_DISPLAY:-}\" \\\n");
        fprintf(f, "  --share-net \\\n");
        fprintf(f, "  -- '%s' \"$@\"\n", bin_path);
        fclose(f);
        chmod(wrapper_path, 0755);
        printf("\x1b[1;32m-> Wrapper\x1b[0m %s\n", wrapper_path);
    }
    closedir(dir);
}

static int write_install_db(const char *package_name, const char *package_version,
                            const char *pkgdir) {
    bool is_root = (geteuid() == 0);
    char db_root[PATH_MAX];
    if (is_root) {
        snprintf(db_root, sizeof(db_root), "/var/lib/upm/installed");
    } else {
        const char *home = getenv("HOME");
        if (!home) {
            fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to get home directory."));
            return 1;
        }
        snprintf(db_root, sizeof(db_root), "%s/.cache/upm/installed", home);
    }

    if (ensure_dir_recursive(db_root, 0755) != 0) return 1;

    char package_dir[PATH_MAX];
    snprintf(package_dir, sizeof(package_dir), "%s/%s", db_root, package_name);
    if (ensure_dir_recursive(package_dir, 0755) != 0) return 1;

    /* Just record files already in pkgdir — no copying */
    StringList files = {0};
    if (walk_and_record(pkgdir, pkgdir, &files) != 0) {
        string_list_free(&files); return 1;
    }

    yyjson_mut_doc *doc  = yyjson_mut_doc_new(nullptr);
    yyjson_mut_val *root = yyjson_mut_obj(doc);
    yyjson_mut_doc_set_root(doc, root);
    if (package_name)    yyjson_mut_obj_add_str(doc, root, "name",    package_name);
    if (package_version) yyjson_mut_obj_add_str(doc, root, "version", package_version);
    yyjson_mut_obj_add_str(doc, root, "pkg_path", pkgdir);

    yyjson_mut_val *files_arr = yyjson_mut_arr(doc);
    for (size_t i = 0; i < files.count; i++)
        yyjson_mut_arr_add_str(doc, files_arr, files.items[i]);
    yyjson_mut_obj_add_val(doc, root, "files", files_arr);

    char manifest_path[PATH_MAX];
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", package_dir);
    yyjson_write_err err;
    if (!yyjson_mut_write_file(manifest_path, doc, YYJSON_WRITE_PRETTY, nullptr, &err)) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s (%s)\n",
                _("==> Error: Failed to write package manifest:"), manifest_path,
                err.msg ? err.msg : _("unknown error"));
        yyjson_mut_doc_free(doc); string_list_free(&files); return 1;
    }
    yyjson_mut_doc_free(doc);
    string_list_free(&files);
    return 0;
}

/* Run one shell command — sandboxed or native depending on config */
static int run_cmd(const char *pkg_path, const char *src_dir, const char *cmd) {
    if (config_get()->sandbox) {
        char *const args[] = { "-c", (char *)cmd, nullptr };
        return sandbox_run(pkg_path, src_dir, "/bin/sh", args);
    }
    return system(cmd);
}

int perform_build(const char **build_cmds, size_t cmd_count,
                  const char *src_dir, const char *pkg_path) {
    char *cwd = getcwd(nullptr, 0);
    printf("\x1b[1;32m%s\x1b[0m\n", _("-> Performing build..."));
    printf("\x1b[1;34m-> ");
    printf(_("Changing directory to %s..."), src_dir);
    printf("\x1b[0m\n");

    if (chdir(src_dir) != 0) {
        fprintf(stderr, "\x1b[31;1m%s %s\x1b[0m\n",
                _("==> Error: Failed to change directory to"), src_dir);
        free(cwd); return 1;
    }

    for (size_t i = 0; i < cmd_count; i++) {
        if (run_cmd(pkg_path, src_dir, build_cmds[i]) != 0) {
            fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to execute command"));
            chdir(cwd); free(cwd); return 1;
        }
    }

    chdir(cwd);
    free(cwd);
    return 0;
}

int perform_install(const char **install_cmds, size_t cmd_count,
                    const char *src_dir, const char *pkg_path,
                    const char *package_name, const char *package_version) {
    char *cwd = getcwd(nullptr, 0);
    printf("\x1b[1;32m%s\x1b[0m\n", _("-> Performing install..."));

    if (ensure_dir_recursive(pkg_path, 0755) != 0) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n",
                _("==> Error: Failed to create package directory:"), pkg_path);
        free(cwd); return 1;
    }

    setenv("pkgdir", pkg_path, 1);

    printf(_("-> Changing directory to %s..."), src_dir);
    printf("\n");
    if (chdir(src_dir) != 0) {
        fprintf(stderr, "\x1b[31;1m%s %s\x1b[0m\n",
                _("==> Error: Failed to change directory to"), src_dir);
        free(cwd); return 1;
    }

    printf("%s\n", _("-> Running install commands..."));
    for (size_t i = 0; i < cmd_count; i++) {
        if (run_cmd(pkg_path, src_dir, install_cmds[i]) != 0) {
            fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Install command failed."));
            chdir(cwd); free(cwd); return 1;
        }
    }

    printf("\x1b[1;32m%s\x1b[0m\n", _("-> Writing install database..."));
    if (write_install_db(package_name, package_version, pkg_path) != 0) {
        chdir(cwd); free(cwd); return 1;
    }
    link_binaries(pkg_path, package_name, package_version);

    chdir(cwd);
    free(cwd);
    return 0;
}

int install_func(Args *args) {
    if (args->packages_count < 1) {
        fprintf(stderr, "\x1b[1;33m%s\x1b[0m\n", _("-> No work to do."));
        return 0;
    }

    for (int pkg_idx = 0; pkg_idx < args->packages_count; pkg_idx++) {
        const char *package = args->packages[pkg_idx];

        char *ext = get_extension(package);
        if (strcmp(ext, ".zst") == 0 && ends_with(package, ".tar.zst")) {
            free(ext);

            char *absolute_path = get_absolute_path(package);
            char *filename      = get_filename(absolute_path);

            char dest_path[PATH_MAX];
            const char *home = getenv("HOME");
            if (geteuid() == 0)
                snprintf(dest_path, sizeof(dest_path), "/tmp/upm_%s", filename);
            else
                snprintf(dest_path, sizeof(dest_path), "%s/.cache/upm/%s", home, filename);

            if (decompress(absolute_path, filename, dest_path) != 0) {
                free(absolute_path); free(filename); return 1;
            }

            ParseResult parse_result = parse_ubuild(dest_path);
            if (parse_result.status != 0) {
                free(absolute_path); free(filename); return parse_result.status;
            }

            if (!print_pre_install_info(&parse_result.ubuild, 1)) {
                free(absolute_path); free(filename);
                ubuild_free(&parse_result.ubuild); return 2;
            }

            const char *pkg_name    = parse_result.ubuild.name    ? parse_result.ubuild.name    : "package";
            const char *pkg_version = parse_result.ubuild.version ? parse_result.ubuild.version : "unknown";

            char pkg_path[PATH_MAX];
            get_pkg_path(pkg_path, sizeof(pkg_path), pkg_name, pkg_version);
            ensure_dir_recursive(pkg_path, 0755);

            if (strcmp(parse_result.ubuild.type, "compile") == 0) {
                if (perform_build(parse_result.ubuild.build,
                                  parse_result.ubuild.build_count,
                                  dest_path, pkg_path) != 0) {
                    free(absolute_path); free(filename);
                    ubuild_free(&parse_result.ubuild); return 1;
                }
                if (perform_install(parse_result.ubuild.install,
                                    parse_result.ubuild.install_count,
                                    dest_path, pkg_path,
                                    pkg_name, pkg_version) != 0) {
                    free(absolute_path); free(filename);
                    ubuild_free(&parse_result.ubuild); return 1;
                }
            }

            remove_path_recursive(dest_path);
            free(absolute_path);
            free(filename);
            ubuild_free(&parse_result.ubuild);
        } else {
            free(ext);
        }
    }
    return 0;
}
