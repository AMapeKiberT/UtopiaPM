#ifndef UPM_SERIALIZE_H
#define UPM_SERIALIZE_H

#include "yyjson.h"
#include "../utils/arena.h"

typedef struct {
    /* All char* fields point into arena — do NOT free individually. */
    Arena *arena;

    const char *name;
    const char *description;
    const char *arch;
    const char *version;
    const char *repository;
    const char *url;
    const char *author;
    const char *source;
    const char *type;
    const char *license;

    const char **deps;
    size_t       deps_count;

    const char **opt_deps;
    size_t       opt_deps_count;

    const char **build_deps;
    size_t       build_deps_count;

    const char **build;
    size_t       build_count;

    const char **install;
    size_t       install_count;

    const char **install_root;
    size_t       install_root_count;
} Ubuild;

void ubuild_init(Ubuild *ubuild);

/* Single free releases all strings at once via arena. */
void ubuild_free(Ubuild *ubuild);

int  serialize_ubuild(const char *json_string, size_t json_len, Ubuild *out);

#endif /* UPM_SERIALIZE_H */
