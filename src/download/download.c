//
// Created by amapekibert on 11/7/25.
//

#include <stdio.h>
#include <stdlib.h>
#include <curl/curl.h>
#include <unistd.h>
#include <pwd.h>
#include <string.h>

#include "../utils/locales.h"  // ← обов'язково для _()

static char downloaded_file[4096] = {0};
static char archive_name[4096] = {0};

int downloading() {
    CURL *curl = curl_easy_init();

    if (!curl) {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("Failed to initialize CURL"));
        return -1;
    }

    // Parse to json soon...
    const char *site = "https://london.mirror.pkgbuild.com";
    const char *repo = "extra";
    const char *arch = "x86_64";
    const char *pkgname = "sddm";
    const char *pkgver = "0.21.0-6";

    // get home directory:
    const char *home_dir = getenv("HOME");
    if (home_dir == NULL) {
        /* If not home variable: */
        struct passwd *pw = getpwuid(getuid());
        if (pw) {
            home_dir = pw->pw_dir;
        } else {
            fprintf(stderr, "\x1b[31;1m%s\x1b[0m\n", _("Could not determine home directory"));
            curl_easy_cleanup(curl);
            return -1;
        }
    }

    // Path to file:
    char filename[4096];
    char url[4096];
    char cache_dir[4096];

    snprintf(filename, sizeof(filename), "%s-%s-%s.pkg.tar.zst", pkgname, pkgver, arch);
    snprintf(url, sizeof(url), "%s/%s/os/%s/%s", site, repo, arch, filename);
    snprintf(cache_dir, sizeof(cache_dir), "%s/.var/cache/upm/pkg/", home_dir);

    snprintf(downloaded_file, sizeof(downloaded_file), "%s%s",
             cache_dir, filename);
    snprintf(archive_name, sizeof(archive_name), "%s-%s",
             pkgname, pkgver);

    // Opening file:
    FILE *file = fopen(downloaded_file, "wb");

    if (file) {
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

        printf("\x1b[1;34m-> %s\x1b[0m %s\n", _("Downloading:"), filename);

        CURLcode res = curl_easy_perform(curl);

        if (res == CURLE_OK) {
            printf("\x1b[1;32m-> %s\x1b[0m %s\n", _("File downloaded successfully to:"), downloaded_file);
        } else {
            fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n",
                    _("Download failed:"), curl_easy_strerror(res));
            downloaded_file[0] = '\0';
        }

        fclose(file);
    } else {
        fprintf(stderr, "\x1b[31;1m%s\x1b[0m %s\n", _("Failed to open file:"), downloaded_file);
        downloaded_file[0] = '\0';
    }

    // Cleaning curl:
    curl_easy_cleanup(curl);
    return 0;
}

const char* getDownloadedFile() {
    return downloaded_file[0] ? downloaded_file : NULL;
}

const char* getArchiveName() {
    return archive_name[0] ? archive_name : NULL;
}