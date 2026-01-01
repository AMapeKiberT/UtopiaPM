//
// Created by amapekibert on 11/28/25.
//

#include "parse_ubuild.h"
#include "serialize.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../utils/locales.h"

ParseResult parse_ubuild(const char* pkgPath) {
    ParseResult result;
    result.status = -1;
    ubuild_init(&result.ubuild);

    char* filepath = malloc(strlen(pkgPath) + 20);
    sprintf(filepath, "%s/ubuild.json", pkgPath);

    FILE* is = fopen(filepath, "r");
    free(filepath);

    if (!is) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("==> Error: Can't open ubuild.json\n"));;
        return result;
    }

    char* jsonString = malloc(1);
    jsonString[0] = '\0';
    size_t jsonLen = 0;

    char line[1024];
    while (fgets(line, sizeof(line), is)) {
        size_t lineLen = strlen(line);
        jsonString = realloc(jsonString, jsonLen + lineLen + 1);
        strcat(jsonString, line);
        jsonLen += lineLen;
    }

    fclose(is);

    serialize_ubuild(jsonString, jsonLen, &result.ubuild);
    free(jsonString);

    result.status = 0;
    return result;
}