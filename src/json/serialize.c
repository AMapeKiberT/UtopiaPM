#include "serialize.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../utils/locales.h"

void ubuild_init(Ubuild *u) {
    if (!u) return;
    memset(u, 0, sizeof(*u));
}

/* arena_free releases ALL strings in one shot — O(1) cleanup */
void ubuild_free(Ubuild *u) {
    if (!u) return;
    arena_free(u->arena);
    memset(u, 0, sizeof(*u));
}

/* Parse a JSON array into a const char** allocated from arena.
 * Array of pointers itself also lives in the arena.           */
static const char **parse_array(Arena *a, yyjson_val *arr, size_t *out_count) {
    if (!arr || !out_count) { if (out_count) *out_count = 0; return nullptr; }

    size_t n = yyjson_arr_size(arr);
    *out_count = n;
    if (n == 0) return nullptr;

    const char **buf = arena_alloc(a, n * sizeof(char *));
    if (!buf) { *out_count = 0; return nullptr; }

    yyjson_arr_iter it;
    yyjson_arr_iter_init(arr, &it);
    yyjson_val *val;
    size_t i = 0;
    while ((val = yyjson_arr_iter_next(&it)) && i < n)
        buf[i++] = arena_strdup(a, yyjson_get_str(val));

    return buf;
}

int serialize_ubuild(const char *json, size_t json_len, Ubuild *out) {
    if (!json || !out) return -1;

    ubuild_init(out);

    /* 64 KB initial arena — grows automatically if needed */
    out->arena = arena_new(64 * 1024);
    if (!out->arena) return -1;

    yyjson_doc *doc = yyjson_read(json, json_len, 0);
    if (!doc) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Failed to parse JSON"));
        arena_free(out->arena);
        out->arena = nullptr;
        return -1;
    }

    yyjson_val *root = yyjson_doc_get_root(doc);
    if (!root) { yyjson_doc_free(doc); ubuild_free(out); return -1; }

    Arena *a = out->arena;
#define STR(key) arena_strdup(a, yyjson_get_str(yyjson_obj_get(root, key)))
    out->name        = STR("name");
    out->description = STR("description");
    out->arch        = STR("arch");
    out->version     = STR("version");
    out->repository  = STR("repository");
    out->url         = STR("url");
    out->author      = STR("author");
    out->source      = STR("source");
    out->type        = STR("type");
    out->license     = STR("license");
#undef STR

#define ARR(key, field) \
    out->field = parse_array(a, yyjson_obj_get(root, key), &out->field##_count)
    ARR("deps",         deps);
    ARR("opt_deps",     opt_deps);
    ARR("build_deps",   build_deps);
    ARR("build",        build);
    ARR("install",      install);
    ARR("install_root", install_root);
#undef ARR

    yyjson_doc_free(doc);
    return 0;
}
