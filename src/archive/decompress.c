//
// Created by amapekibert on 11/7/25.
//

#include "decompress.h"
#include <archive.h>
#include <archive_entry.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../utils/locales.h"

int decompress(const char *archive_path, const char *archive_name, const char *destination)
{
    if (archive_path == NULL) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("No downloaded file found"));
        return 1;
    }

    printf("\x1b[1;34m-> %s\x1b[0m\n", _("Extracting package..."));

    mkdir(destination, 0755);
    const char *target_dir = destination;

    struct archive_entry *entry;

    struct archive *a = archive_read_new();
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);
    int r = archive_read_open_filename(a, archive_path, 10240);
    if (r != ARCHIVE_OK) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n",
                _("Failed to open archive:"), archive_error_string(a));
        archive_read_free(a);
        return 1;
    }

    while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
        const char* current_file = archive_entry_pathname(entry);

        char *full_output_path = NULL;
        asprintf(&full_output_path, "%s/%s", target_dir, current_file);

        char dir_path[4096];
        strncpy(dir_path, full_output_path, sizeof(dir_path) - 1);
        dir_path[sizeof(dir_path) - 1] = '\0';

        char *last_slash = strrchr(dir_path, '/');
        if (last_slash) *last_slash = '\0';
        else dir_path[0] = '\0';

        for (char *p = dir_path + 1; *p; p++) {
            if (*p == '/') {
                *p = '\0';
                mkdir(dir_path, 0755);
                *p = '/';
            }
        }
        mkdir(dir_path, 0755);

        const char *original_path = archive_entry_pathname(entry);
        archive_entry_set_pathname(entry, full_output_path);

        r = archive_read_extract(a, entry, ARCHIVE_EXTRACT_TIME);
        if (r != ARCHIVE_OK) {
            // ADD LOGGING
            // fprintf(stderr, "\x1b[33;1m%s\x1b[0m %s: %s\n",
            //         _("Warning: Failed to extract"), current_file, archive_error_string(a));
        }

        free(full_output_path);
    }

    archive_read_close(a);
    archive_read_free(a);
    printf("\x1b[1;32m-> %s\x1b[0m %s\n", _("Extracted successfully to:"), target_dir);
    return 0;
}