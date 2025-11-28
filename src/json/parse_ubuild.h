//
// Created by amapekibert on 11/28/25.
//

#ifndef UPM_PARSE_UBUILD_H
#define UPM_PARSE_UBUILD_H

#include "serialize.h"

typedef struct {
    int status;
    Ubuild ubuild;
} ParseResult;

ParseResult parse_ubuild(const char* pkgPath);

#endif //UPM_PARSE_UBUILD_H