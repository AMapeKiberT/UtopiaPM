//
// Created by amapekibert on 11/28/25.
//

#include "serialize.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../utils/locales.h"

static char* safe_strdup(const char* str) {
    if (!str) {
        return NULL;
    }
    return strdup(str);
}

char** parse_array(yyjson_val* element, size_t* out_count) {
    if (!element || !out_count) {
        if (out_count) {
            *out_count = 0;
        }
        return NULL;
    }

    size_t arr_size = yyjson_arr_size(element);
    *out_count = arr_size;

    if (arr_size == 0) {
        return NULL;
    }

    char** buf = malloc(arr_size * sizeof(char*));
    if (!buf) {
        *out_count = 0;
        return NULL;
    }

    yyjson_val* val;
    yyjson_arr_iter iter;
    yyjson_arr_iter_init(element, &iter);

    size_t idx = 0;
    while ((val = yyjson_arr_iter_next(&iter)) && idx < arr_size) {
        const char* str = yyjson_get_str(val);
        buf[idx] = safe_strdup(str);
        if (!buf[idx] && str) {
            for (size_t i = 0; i < idx; i++) {
                free(buf[i]);
            }
            free(buf);
            *out_count = 0;
            return NULL;
        }
        idx++;
    }

    return buf;
}

void free_string_array(char** array, size_t count) {
    if (!array) {
        return;
    }
    for (size_t i = 0; i < count; i++) {
        free(array[i]);
    }
    free(array);
}

void ubuild_init(Ubuild* ubuild) {
    if (!ubuild) {
        return;
    }
    memset(ubuild, 0, sizeof(Ubuild));
}

void ubuild_free(Ubuild* ubuild) {
    if (!ubuild) {
        return;
    }

    free(ubuild->name);
    free(ubuild->description);
    free(ubuild->arch);
    free(ubuild->version);
    free(ubuild->repository);
    free(ubuild->url);
    free(ubuild->author);
    free(ubuild->source);
    free(ubuild->type);
    free(ubuild->license);

    free_string_array(ubuild->deps, ubuild->deps_count);
    free_string_array(ubuild->opt_deps, ubuild->opt_deps_count);
    free_string_array(ubuild->build_deps, ubuild->build_deps_count);
    free_string_array(ubuild->build, ubuild->build_count);
    free_string_array(ubuild->install, ubuild->install_count);
    free_string_array(ubuild->install_root, ubuild->install_root_count);

    memset(ubuild, 0, sizeof(Ubuild));
}

int serialize_ubuild(const char* json_string, size_t json_len, Ubuild* out_ubuild) {
    if (!json_string || !out_ubuild) {
        return -1;
    }

    ubuild_init(out_ubuild);

    yyjson_doc* document = yyjson_read(json_string, json_len, 0);
    if (!document) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to parse JSON"));;
        return -1;
    }

    yyjson_val* root = yyjson_doc_get_root(document);
    if (!root) {
        yyjson_doc_free(document);
        return -1;
    }

    yyjson_val* name = yyjson_obj_get(root, "name");
    yyjson_val* description = yyjson_obj_get(root, "description");
    yyjson_val* arch = yyjson_obj_get(root, "arch");
    yyjson_val* version = yyjson_obj_get(root, "version");
    yyjson_val* repository = yyjson_obj_get(root, "repository");
    yyjson_val* url = yyjson_obj_get(root, "url");
    yyjson_val* author = yyjson_obj_get(root, "author");
    yyjson_val* source = yyjson_obj_get(root, "source");
    yyjson_val* type = yyjson_obj_get(root, "type");
    yyjson_val* license = yyjson_obj_get(root, "license");

    out_ubuild->name = safe_strdup(yyjson_get_str(name));
    out_ubuild->description = safe_strdup(yyjson_get_str(description));
    out_ubuild->arch = safe_strdup(yyjson_get_str(arch));
    out_ubuild->version = safe_strdup(yyjson_get_str(version));
    out_ubuild->repository = safe_strdup(yyjson_get_str(repository));
    out_ubuild->url = safe_strdup(yyjson_get_str(url));
    out_ubuild->author = safe_strdup(yyjson_get_str(author));
    out_ubuild->source = safe_strdup(yyjson_get_str(source));
    out_ubuild->type = safe_strdup(yyjson_get_str(type));
    out_ubuild->license = safe_strdup(yyjson_get_str(license));

    out_ubuild->deps = parse_array(yyjson_obj_get(root, "deps"), &out_ubuild->deps_count);
    out_ubuild->opt_deps = parse_array(yyjson_obj_get(root, "opt_deps"), &out_ubuild->opt_deps_count);
    out_ubuild->build_deps = parse_array(yyjson_obj_get(root, "build_deps"), &out_ubuild->build_deps_count);
    out_ubuild->build = parse_array(yyjson_obj_get(root, "build"), &out_ubuild->build_count);
    out_ubuild->install = parse_array(yyjson_obj_get(root, "install"), &out_ubuild->install_count);
    out_ubuild->install_root = parse_array(yyjson_obj_get(root, "install_root"), &out_ubuild->install_root_count);

    yyjson_doc_free(document);
    return 0;
}