#include "init_dirs.h"
#include "upm_compat.h"

#include <libintl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pwd.h>

/* Returns the current username via getpwuid — POSIX, no popen needed.
 * Caller must NOT free: pointer is into static/passwd memory.         */
const char *whoami(void) {
    struct passwd *pw = getpwuid(getuid());
    return pw ? pw->pw_name : NULL;
}

static struct stat st;

bool check_for_existence(const char *path) {
    return stat(path, &st) == 0;
}

static int create_directory(const char *path) {
    return mkdir(path, 0700);
}

/* Return codes:
 * 0 - OK
 * 1 - error
 * 2 - user is root  */
int init_dirs(void) {
    const char *home = getenv("HOME");
    const char *username = whoami();

    if (!home || !username) return 1;
    if (strcmp(username, "root") == 0) return 2;

    char path1[PATH_MAX];
    char path2[PATH_MAX];

    snprintf(path1, sizeof(path1), "%s/.bin",   home);
    snprintf(path2, sizeof(path2), "%s/.cache", home);

    if (!check_for_existence(path1) && create_directory(path1) != 0)
        printf("\x1b[1;31m%s\x1b[0m\n\n", _("Error: failed to create directory ~/.bin"));

    if (!check_for_existence(path2) && create_directory(path2) != 0)
        printf("\x1b[1;31m%s\x1b[0m\n\n", _("Error: failed to create directory ~/.cache"));

    return 0;
}
