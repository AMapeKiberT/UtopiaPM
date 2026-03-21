#include "decompress.h"
#include <archive.h>
#include <archive_entry.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../utils/locales.h"
#include "../utils/upm_compat.h"

int decompress(const char *archive_path, const char *archive_name, const char *destination)
{
    if (!archive_path) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("No downloaded file found"));
        return 1;
    }

    printf("\x1b[1;34m-> %s\x1b[0m\n", _("Extracting package..."));

    mkdir(destination, 0755);

    struct archive       *a = archive_read_new();
    struct archive_entry *entry;

    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);

    if (archive_read_open_filename(a, archive_path, 10240) != ARCHIVE_OK) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n",
                _("Failed to open archive:"), archive_error_string(a));
        archive_read_free(a);
        return 1;
    }

    char full_output_path[PATH_MAX];

    while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
        const char *current_file = archive_entry_pathname(entry);

        snprintf(full_output_path, sizeof(full_output_path),
                 "%s/%s", destination, current_file);

        /* mkdir -p for parent dir */
        char dir_path[PATH_MAX];
        snprintf(dir_path, sizeof(dir_path), "%s", full_output_path);
        char *last_slash = strrchr(dir_path, '/');
        if (last_slash) {
            *last_slash = '\0';
            for (char *p = dir_path + 1; *p; p++) {
                if (*p == '/') {
                    *p = '\0';
                    mkdir(dir_path, 0755);
                    *p = '/';
                }
            }
            mkdir(dir_path, 0755);
        }

        archive_entry_set_pathname(entry, full_output_path);
        archive_read_extract(a, entry, ARCHIVE_EXTRACT_TIME);
    }

    archive_read_close(a);
    archive_read_free(a);
    printf("\x1b[1;32m-> %s\x1b[0m %s\n", _("Extracted successfully to:"), destination);
    return 0;
}
