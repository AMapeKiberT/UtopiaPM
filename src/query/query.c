//
// Created by amapekibert on 2/14/26.
//

#include "query.h"

#include <dirent.h>
#include <errno.h>
#include <linux/limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "yyjson.h"
#include "../utils/locales.h"

static int get_db_root(char* out_path, size_t out_size) {
    const char* home = getenv("HOME");
    if (geteuid() == 0) {
        snprintf(out_path, out_size, "/var/lib/upm/installed");
        return 0;
    }
    if (!home) {
        return 1;
    }
    snprintf(out_path, out_size, "%s/.cache/upm/installed", home);
    return 0;
}

static bool file_exists(const char* path) {
    return access(path, F_OK) == 0;
}

static int read_manifest(const char* manifest_path,
                         char** out_name,
                         char** out_version,
                         size_t* out_files_count,
                         yyjson_doc** out_doc) {
    yyjson_doc* doc = yyjson_read_file(manifest_path, 0, NULL, NULL);
    if (!doc) {
        return 1;
    }

    yyjson_val* root = yyjson_doc_get_root(doc);
    yyjson_val* name_val = yyjson_obj_get(root, "name");
    yyjson_val* version_val = yyjson_obj_get(root, "version");
    yyjson_val* files_val = yyjson_obj_get(root, "files");

    if (out_name) {
        const char* name_str = yyjson_get_str(name_val);
        *out_name = name_str ? strdup(name_str) : NULL;
    }
    if (out_version) {
        const char* ver_str = yyjson_get_str(version_val);
        *out_version = ver_str ? strdup(ver_str) : NULL;
    }
    if (out_files_count) {
        *out_files_count = files_val ? yyjson_arr_size(files_val) : 0;
    }
    if (out_doc) {
        *out_doc = doc;
    } else {
        yyjson_doc_free(doc);
    }

    return 0;
}

static int print_manifest_summary(const char* manifest_path, bool info) {
    char* name = NULL;
    char* version = NULL;
    size_t files_count = 0;
    yyjson_doc* doc = NULL;

    if (read_manifest(manifest_path, &name, &version, &files_count, &doc) != 0) {
        return 1;
    }

    printf("%s", name ? name : "unknown");
    if (version) {
        printf(" %s", version);
    }
    printf("\n");

    if (info) {
        printf("%s %zu\n", _("Files:"), files_count);
        yyjson_val* root = yyjson_doc_get_root(doc);
        yyjson_val* files_val = yyjson_obj_get(root, "files");
        if (files_val && yyjson_is_arr(files_val)) {
            yyjson_arr_iter iter;
            yyjson_arr_iter_init(files_val, &iter);
            yyjson_val* val;
            while ((val = yyjson_arr_iter_next(&iter)) != NULL) {
                const char* path = yyjson_get_str(val);
                if (path) {
                    printf("  %s\n", path);
                }
            }
        }
    }

    yyjson_doc_free(doc);
    free(name);
    free(version);
    return 0;
}

static int query_single(const char* package, bool info) {
    char db_root[PATH_MAX];
    if (get_db_root(db_root, sizeof(db_root)) != 0) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to get home directory."));
        return 1;
    }

    char manifest_path[PATH_MAX];
    snprintf(manifest_path, sizeof(manifest_path), "%s/%s/manifest.json", db_root, package);
    if (!file_exists(manifest_path)) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n", _("==> Error: package not found in local database:"), package);
        return 1;
    }

    return print_manifest_summary(manifest_path, info);
}

static int query_list(const char* filter, bool info) {
    char db_root[PATH_MAX];
    if (get_db_root(db_root, sizeof(db_root)) != 0) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to get home directory."));
        return 1;
    }

    DIR* dir = opendir(db_root);
    if (!dir) {
        if (errno == ENOENT) {
            printf("%s\n", _("No packages installed."));
            return 0;
        }
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to open local database."));
        return 1;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        char manifest_path[PATH_MAX];
        snprintf(manifest_path, sizeof(manifest_path), "%s/%s/manifest.json", db_root, entry->d_name);
        if (!file_exists(manifest_path)) {
            continue;
        }
        if (filter && filter[0] != '\0' && !strstr(entry->d_name, filter)) {
            continue;
        }
        print_manifest_summary(manifest_path, info);
    }

    closedir(dir);
    return 0;
}

static int query_count(const char* filter) {
    char db_root[PATH_MAX];
    if (get_db_root(db_root, sizeof(db_root)) != 0) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to get home directory."));
        return 1;
    }

    DIR* dir = opendir(db_root);
    if (!dir) {
        if (errno == ENOENT) {
            printf("0\n");
            return 0;
        }
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to open local database."));
        return 1;
    }

    size_t count = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        if (filter && filter[0] != '\0' && !strstr(entry->d_name, filter)) {
            continue;
        }
        char manifest_path[PATH_MAX];
        snprintf(manifest_path, sizeof(manifest_path), "%s/%s/manifest.json", db_root, entry->d_name);
        if (file_exists(manifest_path)) {
            count++;
        }
    }

    closedir(dir);
    printf("%zu\n", count);
    return 0;
}

int query_func(Args* args) {
    if (args->count) {
        const char* filter = args->packages_count > 0 ? args->packages[0] : NULL;
        return query_count(filter);
    }

    if (args->packages_count == 0) {
        const char* filter = args->search ? "" : NULL;
        return query_list(filter, args->info);
    }

    int result = 0;
    for (int i = 0; i < args->packages_count; i++) {
        const char* package = args->packages[i];
        if (!package) {
            continue;
        }
        if (args->search) {
            result |= query_list(package, args->info);
        } else {
            result |= query_single(package, args->info);
        }
    }

    return result;
}

