#include "sandbox.h"
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int sandbox_run(const char *pkg_path, const char *src_dir,
                const char *bin, char *const args[]) {
    (void)pkg_path;
    (void)src_dir;
    fprintf(stderr, "sandbox: no isolation available on this platform\n");

    pid_t pid = fork();
    if (pid < 0) return 1;
    if (pid == 0) { execvp(bin, args); _exit(127); }

    int status;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}
