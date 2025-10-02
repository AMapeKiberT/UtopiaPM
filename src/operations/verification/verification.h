//
// Created by amapekibert on 9/30/25.
//

#ifndef VERIFICATION_H
#define VERIFICATION_H
#include <string>

int verify_gpg(const std::string& original_file, const std::string& asc_file);
int verify_hash(const std::string& original_file, const std::string& hash_file);

#endif // VERIFICATION_H