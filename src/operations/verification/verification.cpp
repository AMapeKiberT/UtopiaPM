//
// Created by amapekibert on 9/30/25.
//

#include <gpgme.h>
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <fstream>
#include <string>
#include <iomanip>
#include <algorithm>
#include <gcrypt.h>

int verify_gpg(const std::string& original_file, const std::string& asc_file) {

    gpgme_ctx_t ctx;
    gpgme_data_t sig, file;

    // Initialize GPGME:
    gpgme_check_version(nullptr);
    gpgme_new(&ctx);
    gpgme_set_protocol(ctx, GPGME_PROTOCOL_OpenPGP);

    // Open signature file by file descriptor:
    int sigfd = open(asc_file.c_str(), O_RDONLY);
    if (sigfd == -1) {
        std::cout << "\x1b[1;31mError: \x1b[39;1mCannot open signature file\x1b[0m" << std::endl;
        return 1;
    }
    gpgme_data_new_from_fd(&sig, sigfd);

    // Opening original file by file descriptor:
    int filefd = open(original_file.c_str(), O_RDONLY);
    if (filefd == -1) {
        std::cout << "\x1b[1;31mError: \x1b[39;1mCannot open original file\x1b[0m" << std::endl;
        close(sigfd);
        return 1;
    }
    gpgme_data_new_from_fd(&file, filefd);

    // Verify signature:
    gpgme_op_verify(ctx, sig, file, nullptr);

    // Getting verification result:
    gpgme_verify_result_t result = gpgme_op_verify_result(ctx);

    // Cleanup:
    gpgme_data_release(sig);
    gpgme_data_release(file);
    gpgme_release(ctx);
    close(sigfd);
    close(filefd);

    if (result->signatures && result->signatures->status == GPG_ERR_NO_ERROR) {
        return 0;  // Success only if valid
    }
    return 1;  // Error if invalid (e.g., file changed)
}

int verify_hash(const std::string& original_file, const std::string& hash_file) {

    // Initialize libgcrypt library:
    gcry_check_version(nullptr);
    gcry_md_hd_t hd;

    // Open and reading hash context for BLAKE2b-512 algorithm:
    gcry_md_open(&hd, GCRY_MD_BLAKE2B_512, 0);

    // Open and reading original file in binary mode:
    std::ifstream in(original_file, std::ios::binary);
    char buffer[4096];
    while (in) {
        in.read(buffer, sizeof(buffer));
        gcry_md_write(hd, buffer, in.gcount());
    }

    // Reading the hash output from context for BLAKE2b-512:
    unsigned char* digest = gcry_md_read(hd, GCRY_MD_BLAKE2B_512);
    std::stringstream ss;

    // Converting 64-byte digest to lowercase hex string:
    for (int i = 0; i < 64; ++i) {
        ss << std::hex << std::setfill('0') << std::setw(2) << static_cast<int>(digest[i]);
    }
    std::string computed_hash = ss.str();

    // Close the hash context to free resources (Cleaning):
    gcry_md_close(hd);
    std::ifstream hash_in(hash_file);

    // Read the first line from hash file:
    std::string line;
    std::getline(hash_in, line);

    // Find position of '=' in the line of hash line:
    std::size_t pos = line.find('=');

    // Extract everything after '=':
    std::string expected_hash = line.substr(pos + 1);

    // Remove all spaces from hash:
    expected_hash.erase(std::ranges::remove(expected_hash, ' ').begin(), expected_hash.end());

    // Return:
    if (computed_hash == expected_hash) {
        return 0;
    } else {
        return 1;
    }
}