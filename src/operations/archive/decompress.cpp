//
// Created by amapekibert on 9/26/25.
//

#include <archive.h>
#include <archive_entry.h>
#include <iostream>
#include <filesystem>
#include <unistd.h>
#include <pwd.h>
#include "decompress.h"

int decompress(const std::string &archive_path, const std::string &archive_name, const std::string &destination) {
    if (archive_path.empty()) {
        std::cerr << "No downloaded file found" << std::endl;
        return 1;
    }

    std::cout << "\x1b[1m-> Extracting package..." << std::endl;

    // set path to extract
    std::filesystem::create_directory(destination);
    const std::string& target_dir = destination;

    struct archive_entry *entry;

    struct archive *a = archive_read_new();
    // add support zstd and tar
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);
    int r = archive_read_open_filename(a, archive_path.c_str(), 10240);
    if (r != ARCHIVE_OK) {
        std::cerr << "\x1b[31;1mError: \x1b[39mFailed to open archive: " << archive_error_string(a) << "\x1b[0m" << std::endl;
        archive_read_free(a);
        return 1;
    }

    while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
        const char* current_file = archive_entry_pathname(entry);
        std::string full_output_path = target_dir + "/" + current_file;

        //std::cout << "Extracting: " << current_file << " to " << full_output_path << std::endl;

        // creating dirs:
        std::string dir_path = full_output_path.substr(0, full_output_path.find_last_of('/'));
        std::filesystem::create_directories(dir_path);

        // extracting files:
        archive_entry_set_pathname(entry, full_output_path.c_str());

        r = archive_read_extract(a, entry, ARCHIVE_EXTRACT_TIME);
        if (r != ARCHIVE_OK) {
            //std::cerr << "\x1b[33;1mWarning: \x1b[39mFailed to extract " << current_file << ": " << archive_error_string(a) << "\x1b[0m" << std::endl;
            // ADD LOGGING
        }
    }

    archive_read_free(a);
    std::cout << "\x1b[1m-> Extracted successfully to " << target_dir << "\x1b[0m" << std::endl;
    return 0;
}