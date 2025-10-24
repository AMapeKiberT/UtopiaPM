//
// Created by nam on 21.10.2025.
//

#include <stdio.h>
#include <stdlib.h>
#include <linux/limits.h>

#include "../../utils/init_dirs.h"
#include "test_dirs.h"

int test_dirs() {
    const int result = init_dirs();
    char * homeEnv = getenv("HOME");
    if (result == 2) {
        printf("OK. Running as root (%d)\n", result);
        return 0;
    }
    if (result != 0) {
        printf("Error: one of functions has failed in init_dirs\n");
        printf("Error code: %d\n", result);
        return result;
    }
    char path_1[PATH_MAX];
    char path_2[PATH_MAX];

    snprintf(path_1, sizeof(path_1), "%s/.bin", homeEnv);
    snprintf(path_2, sizeof(path_2), "%s/.cache", homeEnv);
    if (check_for_existence(path_1)) {
        printf("OK. ~/.bin exists\n");
    } else {
        printf("Error: ~/.bin does not exist\n");
        return 1;
    }
    if (check_for_existence(path_2)) {
        printf("OK. ~/.cache exists\n");
    } else {
        printf("Error: ~/.cache does not exist\n");
        return 1;
    }
    return 0;
}