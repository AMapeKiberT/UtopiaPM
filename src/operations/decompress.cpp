//
// Created by amapekibert on 9/26/25.
//

#include <archive.h>
#include <archive_entry.h>
#include <iostream>
#include <filesystem>
#include <unistd.h>
#include <pwd.h>
#include "download.h"

int decompress() {
    // getting path to downloaded file:
    const std::string& archive_path = getDownloadedFile();
    if (archive_path.empty()) {
        std::cerr << "No downloaded file found" << std::endl;
        return 1;
    }

    // defining home directory
    const char* homeDir = getenv("HOME");
    if (homeDir == nullptr) {
        // if not home variable:
        struct passwd* pw = getpwuid(getuid());
        if (pw) {
            homeDir = pw->pw_dir;
        } else {
            std::cerr << "Couldn't determine home directory" << std::endl;
            return 1;
        }
    }

    const std::string& archive_name = getArchiveName();
    // set path to extract
    std::string target_dir = std::string(homeDir) + "/.bin/" + archive_name + "/";
    std::filesystem::create_directories(target_dir);

    struct archive *a;
    struct archive_entry *entry;
    int r;

    a = archive_read_new();
    // add support zstd and tar
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);
    r = archive_read_open_filename(a, archive_path.c_str(), 10240);
    if (r != ARCHIVE_OK) {
        std::cerr << "error open archive: " << archive_error_string(a) << std::endl;
        archive_read_free(a);
        return 1;
    }

    while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
        const char* current_file = archive_entry_pathname(entry);
        std::string full_output_path = target_dir + current_file;

        std::cout << "Extracting: " << current_file << " to " << full_output_path << std::endl;

        // creating dirs:
        std::string dir_path = full_output_path.substr(0, full_output_path.find_last_of('/'));
        std::filesystem::create_directories(dir_path);

        // extracting files:
        archive_entry_set_pathname(entry, full_output_path.c_str());

        r = archive_read_extract(a, entry, ARCHIVE_EXTRACT_TIME);
        if (r != ARCHIVE_OK) {
            std::cerr << "Error extracting " << current_file << ": " << archive_error_string(a) << std::endl;
        }
    }

    archive_read_free(a);
    std::cout << "Extraction completed to " << target_dir << std::endl;
    return 0;
}