#ifndef UPM_SANDBOX_H
#define UPM_SANDBOX_H

/* Run binary in a sandbox.
 * pkg_path — install destination (e.g. ~/pkg/git@2.43)
 * src_dir  — working directory inside sandbox (where source code is)
 * bin      — binary to execute
 * args     — NULL-terminated argv (without bin)
 * Returns exit code of the process. */
int sandbox_run(const char *pkg_path, const char *src_dir,
                const char *bin, char *const args[]);

#endif /* UPM_SANDBOX_H */
