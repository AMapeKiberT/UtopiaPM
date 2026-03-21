#include "sandbox.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static void mkdir_p(const char *path) {
    char tmp[4096];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') { *p = '\0'; mkdir(tmp, 0755); *p = '/'; }
    }
    mkdir(tmp, 0755);
}

static int is_real_dir(const char *path) {
    struct stat st;
    return lstat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static int add_dir(char **argv, int i,
                   const char *path, const char *dest,
                   const char *symlink_target) {
    if (is_real_dir(path)) {
        argv[i++] = "--ro-bind";
        argv[i++] = (char *)path;
        argv[i++] = (char *)dest;
    } else {
        argv[i++] = "--symlink";
        argv[i++] = (char *)symlink_target;
        argv[i++] = (char *)dest;
    }
    return i;
}

int sandbox_run(const char *pkg_path, const char *src_dir,
                const char *bin, char *const args[]) {
    char etc[4096], tmp_dir[4096];
    snprintf(etc,     sizeof(etc),     "%s/etc",  pkg_path);
    snprintf(tmp_dir, sizeof(tmp_dir), "%s/tmp",  pkg_path);
    mkdir_p(etc);
    mkdir_p(tmp_dir);

    /* Real home dir from environment */
    const char *real_home = getenv("HOME");
    if (!real_home) real_home = "/tmp";

    /* ~/.cargo and ~/.rustup for Rust builds */
    char cargo_home[4096], rustup_home[4096];
    snprintf(cargo_home,  sizeof(cargo_home),  "%s/.cargo",  real_home);
    snprintf(rustup_home, sizeof(rustup_home), "%s/.rustup", real_home);

    int argc = 0;
    if (args) while (args[argc]) argc++;

    char **argv = calloc(120 + argc + 1, sizeof(char *));
    if (!argv) return 1;

    int i = 0;
    argv[i++] = "bwrap";

    /* Host system — read-only */
    argv[i++] = "--ro-bind"; argv[i++] = "/usr"; argv[i++] = "/usr";
    if (is_real_dir("/opt")) {
        argv[i++] = "--ro-bind"; argv[i++] = "/opt"; argv[i++] = "/opt";
    }
    i = add_dir(argv, i, "/bin",  "/bin",  "usr/bin");
    i = add_dir(argv, i, "/sbin", "/sbin", "usr/sbin");
    i = add_dir(argv, i, "/lib",  "/lib",  "usr/lib");

    struct stat st;
    if (lstat("/lib64", &st) == 0)
        i = add_dir(argv, i, "/lib64", "/lib64", "usr/lib64");

    /* Source dir — writable for build artifacts */
    argv[i++] = "--bind"; argv[i++] = (char *)src_dir;  argv[i++] = "/build";
    /* pkg_path — install destination */
    argv[i++] = "--bind"; argv[i++] = (char *)pkg_path; argv[i++] = (char *)pkg_path;
    /* Package /etc and /tmp */
    if (is_real_dir("/etc/ssl")) { argv[i++] = "--ro-bind"; argv[i++] = "/etc/ssl"; argv[i++] = "/etc/ssl"; }
    argv[i++] = "--bind"; argv[i++] = etc; argv[i++] = "/etc";
    argv[i++] = "--bind"; argv[i++] = tmp_dir; argv[i++] = "/tmp";

    /* Mount real home so cargo/rustup/cmake caches work */
    if (is_real_dir(real_home)) {
        argv[i++] = "--bind"; argv[i++] = (char *)real_home; argv[i++] = (char *)real_home;
    }

    argv[i++] = "--dev";  argv[i++] = "/dev";
    argv[i++] = "--proc"; argv[i++] = "/proc";
    argv[i++] = "--unshare-all";
    argv[i++] = "--share-net";

    /* Propagate environment variables */
    const char *path_env = getenv("PATH");
    argv[i++] = "--setenv"; argv[i++] = "PATH";
    argv[i++] = (char *)(path_env ? path_env : "/usr/bin:/bin");

    argv[i++] = "--setenv"; argv[i++] = "HOME";
    argv[i++] = (char *)real_home;

    if (is_real_dir(cargo_home)) {
        argv[i++] = "--setenv"; argv[i++] = "CARGO_HOME";
        argv[i++] = cargo_home;
    }
    if (is_real_dir(rustup_home)) {
        argv[i++] = "--setenv"; argv[i++] = "RUSTUP_HOME";
        argv[i++] = rustup_home;
    }

    argv[i++] = "--chdir"; argv[i++] = "/build";
    argv[i++] = (char *)bin;
    for (int j = 0; j < argc; j++) argv[i++] = args[j];
    argv[i] = nullptr;

    pid_t pid = fork();
    if (pid < 0) { free(argv); return 1; }
    if (pid == 0) {
        execvp("bwrap", argv);
        perror("bwrap");
        _exit(127);
    }

    int status;
    waitpid(pid, &status, 0);
    free(argv);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}
