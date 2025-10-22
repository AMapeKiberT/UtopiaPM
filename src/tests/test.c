#include <stdio.h>

#include "dirs/test_dirs.h"

int main() {
    printf("==> Testing Directories...\n");
    const int test_res = test_dirs();
    if (test_res != 0) {
        printf("==> Failed testing directories.\n");
        return test_res;
    }
    printf("==> Done testing directories...\n");
    return 0;
}