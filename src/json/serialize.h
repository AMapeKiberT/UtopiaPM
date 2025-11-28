//
// Created by amapekibert on 11/28/25.
//

#ifndef UPM_SERIALIZE_H
#define UPM_SERIALIZE_H
#include "yyjson.h"

typedef struct {
    char* name;
    char* description;
    char* arch;
    char* version;
    char* repository;
    char* url;
    char* author;
    char* source;
    char* type;
    char* license;

    char** deps;
    size_t deps_count;

    char** opt_deps;
    size_t opt_deps_count;

    char** build_deps;
    size_t build_deps_count;

    char** build;
    size_t build_count;

    char** install;
    size_t install_count;

    char** install_root;
    size_t install_root_count;
} Ubuild;

void ubuild_init(Ubuild* ubuild);
void ubuild_free(Ubuild* ubuild);
int serialize_ubuild(const char* json_string, size_t json_len, Ubuild* out_ubuild);

#endif //UPM_SERIALIZE_H