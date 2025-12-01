#include <stdio.h>
#include "dirs/test_dirs.h"
#include "../utils/locales.h"        // ← обов'язково додай цей include!

int main() {
    printf("%s", _("==> Testing Directories...\n"));
    const int test_res = test_dirs();
    if (test_res != 0) {
        printf("%s", _("==> Failed testing directories.\n"));
        return test_res;
    }
    printf("%s", _("==> Done testing directories...\n"));
    return 0;
}