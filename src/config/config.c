#include "config.h"
#include "../utils/upm_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "yyjson.h"

static UpmConfig g_cfg = {
    .sandbox = true,
    .debug   = false,
};

static void parse_json(UpmConfig *cfg, const char *path) {
    yyjson_doc *doc = yyjson_read_file(path, 0, NULL, NULL);
    if (!doc) return;

    yyjson_val *root = yyjson_doc_get_root(doc);

    yyjson_val *sandbox = yyjson_obj_get(root, "containers");
    if (sandbox && yyjson_is_bool(sandbox))
        cfg->sandbox = yyjson_get_bool(sandbox);

    yyjson_val *debug = yyjson_obj_get(root, "debug");
    if (debug && yyjson_is_bool(debug))
        cfg->debug = yyjson_get_bool(debug);

    yyjson_doc_free(doc);
}

void config_load(UpmConfig *cfg) {
    if (!cfg) cfg = &g_cfg;
    *cfg = (UpmConfig){ .sandbox = true, .debug = false };

    if (geteuid() == 0) {
        parse_json(cfg, "/etc/upm/config.json");
        return;
    }

    char path[PATH_MAX];
    const char *home = getenv("HOME");
    if (home) {
        snprintf(path, sizeof(path), "%s/.config/upm/config.json", home);
        if (access(path, F_OK) == 0) { parse_json(cfg, path); return; }
    }
    parse_json(cfg, "/etc/upm/config.json");
}

const UpmConfig *config_get(void) {
    return &g_cfg;
}
