//
// Created by amapekibert on 11/8/25.
//

#include <gpgme.h>
#include <gcrypt.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "../utils/locales.h"  // обов'язково для _()

int verify_gpg(const char *original_file, const char *asc_file) {
    gpgme_ctx_t ctx;
    gpgme_data_t sig, file;

    // Initialize GPGME:
    gpgme_check_version(NULL);
    gpgme_err_code_t err = gpgme_new(&ctx);
    if (err != GPG_ERR_NO_ERROR) {
        return 1;
    }
    gpgme_set_protocol(ctx, GPGME_PROTOCOL_OpenPGP);

    // Open signature file by file descriptor:
    int sigfd = open(asc_file, O_RDONLY);
    if (sigfd == -1) {
        fprintf(stderr, "\x1b[1;31m%s\x1b[0m\n", _("Error: Cannot open signature file"));
        return 1;
    }
    gpgme_data_new_from_fd(&sig, sigfd);

    int filefd = open(original_file, O_RDONLY);
    if (filefd == -1) {
        fprintf(stderr, "\x1b[1;31m%s\x1b[0m\n", _("Error: Cannot open original file"));
        close(sigfd);
        return 1;
    }

    gpgme_data_new_from_fd(&file, filefd);

    // Verify signature:
    gpgme_op_verify(ctx, sig, file, NULL);

    // Getting verification result:
    gpgme_verify_result_t result = gpgme_op_verify_result(ctx);

    // Cleanup:
    gpgme_data_release(sig);
    gpgme_data_release(file);
    gpgme_release(ctx);
    close(sigfd);
    close(filefd);

    if (result->signatures && result->signatures->status == GPG_ERR_NO_ERROR) {
        return 0;
    }
    return 1;
}

int verify_hash(const char *original_file, const char *hash_file) {
    gcry_check_version(NULL);
    gcry_md_hd_t hd;

    // Open and reading hash context for BLAKE2b-512 algorithm:
    gcry_md_open(&hd, GCRY_MD_BLAKE2B_512, 0);

    // Open and reading original file in binary mode:
    FILE *in = fopen(original_file, "rb");
    if (in == NULL) {
        gcry_md_close(hd);
        fprintf(stderr, "\x1b[1;31m%s\x1b[0m\n", _("Cannot open file for hash verification"));
        return -1;
    }

    char buffer[4096];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), in)) > 0) {
        gcry_md_write(hd, buffer, bytes_read);
    }
    fclose(in);

    unsigned char* digest = gcry_md_read(hd, GCRY_MD_BLAKE2B_512);

    char computed_hash[129];
    for (int i = 0; i < 64; ++i) {
        snprintf(computed_hash + (i * 2), 3, "%02x", (unsigned int)digest[i]);
    }
    computed_hash[128] = '\0';
    gcry_md_close(hd);

    FILE *hash_in = fopen(hash_file, "r");
    if (hash_in == NULL) {
        return 1;
    }

    char line[1024];

    if (fgets(line, sizeof(line), hash_in) == NULL) {
        fclose(hash_in);
        return 1;
    }
    fclose(hash_in);

    char *pos = strchr(line, '=');
    if (pos == NULL) {
        return 1;
    }
    pos++;

    char *expected_hash = pos;

    char *write_ptr = expected_hash;
    for (char *read_ptr = expected_hash; *read_ptr != '\0'; ++read_ptr) {
        if (!isspace((unsigned char)*read_ptr)) {
            *write_ptr++ = *read_ptr;
        }
    }
    *write_ptr = '\0';

    if (strcmp(computed_hash, expected_hash) == 0) {
        return 0;
    } else {
        return 1;
    }
}