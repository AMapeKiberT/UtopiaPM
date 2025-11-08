//
// Created by amapekibert on 11/8/25.
//

#ifndef UPM_VERIFICATION_H
#define UPM_VERIFICATION_H

int verify_gpg(const char *original_file, const char *asc_file);
int verify_hash(const char *original_file, const char *hash_file);

#endif //UPM_VERIFICATION_H