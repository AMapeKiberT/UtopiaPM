//
// Created by amapekibert on 11/8/25.
//

#include "remove.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <stdbool.h>
#include <unistd.h>
#include "../utils/upm_compat.h"
#include <ctype.h>
#include <sys/types.h>
#include "yyjson.h"

#include "../archive/decompress.h"
#include "../json/parse_ubuild.h"
#include "../utils/locales.h"

static bool ends_with(const char* str, const char* suffix) {
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    if (suffix_len > str_len) {
        return false;
    }
    return strcmp(str + str_len - suffix_len, suffix) == 0;
}

static int remove_path_recursive(const char* path) {
    if (!path || path[0] == '\0' || strcmp(path, "/") == 0) {
        return 1;
    }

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

static bool confirm_remove(const char* name) {
    printf("\x1b[1;33m");
    printf(_("Remove %s? [Y/n] "), name);
    printf("\x1b[0m");
    fflush(stdout);

    char answer[32];
    if (fgets(answer, sizeof(answer), stdin) == NULL) {
        return false;
    }

    answer[strcspn(answer, "\n")] = 0;
    if (answer[0] == '\0') {
        return true;
    }

    char first = (char)tolower((unsigned char)answer[0]);
    return first != 'n';
}

static bool is_protected_dir(const char* path) {
    static const char* protected_dirs[] = {
        "/", "/usr", "/etc", "/var", "/opt", "/bin", "/lib", "/lib64", "/sbin", "/usr/local"
    };
    for (size_t i = 0; i < sizeof(protected_dirs) / sizeof(protected_dirs[0]); i++) {
        if (strcmp(path, protected_dirs[i]) == 0) {
            return true;
        }
    }
    return false;
}

static void cleanup_empty_parents(const char* path) {
    char buf[PATH_MAX];
    if (!path || strlen(path) >= sizeof(buf)) {
        return;
    }
    strcpy(buf, path);

    while (true) {
        char* slash = strrchr(buf, '/');
        if (!slash || slash == buf) {
            break;
        }
        *slash = '\0';
        if (is_protected_dir(buf)) {
            break;
        }
        if (rmdir(buf) != 0) {
            break;
        }
    }
}

static int remove_installed_path(const char* path) {
    if (!path || path[0] == '\0') {
        return 0;
    }

    struct stat st;
    if (lstat(path, &st) != 0) {
        return 0;
    }

    int result = 0;
    if (S_ISDIR(st.st_mode)) {
        if (rmdir(path) != 0) {
            result = 1;
        }
    } else {
        if (unlink(path) != 0) {
            result = 1;
        }
    }

    cleanup_empty_parents(path);
    return result;
}

static int remove_from_install_root(const char** paths, size_t count) {
    int errors = 0;
    for (size_t i = 0; i < count; i++) {
        const char* path = paths[i];
        if (remove_installed_path(path) != 0) {
            fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n", _(">> Failed to remove"), path);
            errors++;
        }
    }
    return errors == 0 ? 0 : 1;
}

static void normalize_inplace(const char* path) {
    if (!path) {
        return;
    }
    const char* read_ptr = path;
    char* write_ptr = (char*)path;
    bool last_was_slash = false;
    while (*read_ptr) {
        if (*read_ptr == '/') {
            if (!last_was_slash) {
                *write_ptr++ = *read_ptr;
            }
            last_was_slash = true;
        } else {
            *write_ptr++ = *read_ptr;
            last_was_slash = false;
        }
        read_ptr++;
    }
    *write_ptr = '\0';
}


/* Remove wrapper scripts from local_bin for a given package */
static void unlink_wrappers(const char *package_name, const char *pkg_path) {
    char local_bin[PATH_MAX];
    if (geteuid() == 0) {
        snprintf(local_bin, sizeof(local_bin), "/usr/local/bin");
    } else {
        const char *home = getenv("HOME");
        if (!home) return;
        snprintf(local_bin, sizeof(local_bin), "%s/.local/bin", home);
    }

    /* Find version from pkg_path — last component after @ */
    const char *at = strrchr(pkg_path ? pkg_path : "", '@');
    const char *version = at ? at + 1 : nullptr;
    if (!version) return;

    char bin_dir[PATH_MAX];
    snprintf(bin_dir, sizeof(bin_dir), "%s/usr/bin", pkg_path);

    struct stat st;
    if (stat(bin_dir, &st) != 0 || !S_ISDIR(st.st_mode)) return;

    DIR *dir = opendir(bin_dir);
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        char wrapper[PATH_MAX];
        snprintf(wrapper, sizeof(wrapper), "%s/%s@%s", local_bin, entry->d_name, version);
        if (unlink(wrapper) == 0)
            printf("\x1b[1;32m-> Removed wrapper\x1b[0m %s\n", wrapper);
    }
    closedir(dir);
}

static int remove_by_metadata(const char* package_name) {
    const char* home = getenv("HOME");
    bool is_root = (geteuid() == 0);
    if (!home && !is_root) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to get home directory."));
        return 1;
    }

    char base_dir[PATH_MAX];
    if (is_root) {
        snprintf(base_dir, sizeof(base_dir), "/var/lib/upm/installed");
    } else {
        snprintf(base_dir, sizeof(base_dir), "%s/.cache/upm/installed", home);
    }

    char package_dir[PATH_MAX];
    snprintf(package_dir, sizeof(package_dir), "%s/%s", base_dir, package_name);

    char manifest_path[PATH_MAX];
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", package_dir);

    yyjson_doc* doc = yyjson_read_file(manifest_path, 0, NULL, NULL);
    if (!doc) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n", _("==> Error: package not found in local database:"), package_name);
        return 1;
    }

    yyjson_val* root = yyjson_doc_get_root(doc);
    yyjson_val* files = yyjson_obj_get(root, "files");
    if (!files || !yyjson_is_arr(files)) {
        yyjson_doc_free(doc);
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n", _("==> Error: invalid package manifest:"), package_name);
        return 1;
    }

    size_t count = yyjson_arr_size(files);
    const char** paths = count ? malloc(count * sizeof(char*)) : NULL;
    if (count && !paths) {
        yyjson_doc_free(doc);
        return 1;
    }

    size_t idx = 0;
    yyjson_arr_iter iter;
    yyjson_arr_iter_init(files, &iter);
    yyjson_val* val;
    while ((val = yyjson_arr_iter_next(&iter)) != NULL && idx < count) {
        const char* path = yyjson_get_str(val);
        paths[idx++] = path ? strdup(path) : NULL;
        if (paths[idx - 1]) {
            normalize_inplace(paths[idx - 1]);
        }
    }

    yyjson_doc_free(doc);

    int result = remove_from_install_root(paths, idx);
    for (size_t i = 0; i < idx; i++) {
        free((void*)paths[i]);
    }
    free(paths);

    if (result == 0) {
        /* Get pkg_path from manifest to remove wrappers */
        yyjson_doc* doc2 = yyjson_read_file(manifest_path, 0, NULL, NULL);
        if (doc2) {
            yyjson_val *r2 = yyjson_doc_get_root(doc2);
            const char *pkg_path = yyjson_get_str(yyjson_obj_get(r2, "pkg_path"));
            if (pkg_path) unlink_wrappers(package_name, pkg_path);
            yyjson_doc_free(doc2);
        }
        remove_path_recursive(package_dir);
        printf("\x1b[1;32m%s\x1b[0m %s\n", _("-> Removed"), package_name);
    }

    return result;
}

static int remove_from_ubuild(const char* pkg_dir) {
    ParseResult parse_result = parse_ubuild(pkg_dir);
    if (parse_result.status != 0) {
        return parse_result.status;
    }

    const char* pkg_name = parse_result.ubuild.name ? parse_result.ubuild.name : "package";
    int db_res = remove_by_metadata(pkg_name);
    if (db_res == 0) {
        ubuild_free(&parse_result.ubuild);
        return 0;
    }

    if (!confirm_remove(pkg_name)) {
        ubuild_free(&parse_result.ubuild);
        return 2;
    }

    int result = remove_from_install_root(parse_result.ubuild.install_root,
                                          parse_result.ubuild.install_root_count);
    ubuild_free(&parse_result.ubuild);
    return result;
}

static bool dir_has_ubuild(const char* path) {
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) {
        return false;
    }

    char ubuild_path[PATH_MAX];
    snprintf(ubuild_path, sizeof(ubuild_path), "%s/ubuild.json", path);
    return stat(ubuild_path, &st) == 0;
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

static int remove_from_archive(const char* archive_path) {
    const char* username_c = getenv("USER");
    if (!username_c) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to get username."));
        return 1;
    }

    char* template = malloc(100);
    if (!template) {
        return 1;
    }

    if (strcmp(username_c, "root") == 0) {
        sprintf(template, "/tmp/temp_pkgdir.XXXXXX");
    } else {
        sprintf(template, "/home/%s/.cache/upm/temp_pkgdir.XXXXXX", username_c);
    }

    char* dir_name = mkdtemp(template);
    if (!dir_name) {
        free(template);
        return 1;
    }

    int res = decompress(archive_path, "archive", dir_name);
    if (res != 0) {
        remove_path_recursive(dir_name);
        free(template);
        return res;
    }

    res = remove_from_ubuild(dir_name);
    remove_path_recursive(dir_name);
    free(template);
    return res;
}

int remove_func(Args* args) {
    if (args->packages_count < 1) {
        fprintf(stderr, "\x1b[1;33m%s\x1b[0m\n", _("-> No work to do."));
        return 0;
    }

    for (int i = 0; i < args->packages_count; i++) {
        const char* package = args->packages[i];
        if (!package) {
            continue;
        }

        if (dir_has_ubuild(package)) {
            int res = remove_from_ubuild(package);
            if (res != 0) {
                return res;
            }
            continue;
        }

        if (ends_with(package, ".tar.zst")) {
            char* abs_path = get_absolute_path(package);
            int res = remove_from_archive(abs_path ? abs_path : package);
            free(abs_path);
            if (res != 0) {
                return res;
            }
            continue;
        }

        int res = remove_by_metadata(package);
        if (res != 0) {
            return res;
        }
    }

    return 0;
}
