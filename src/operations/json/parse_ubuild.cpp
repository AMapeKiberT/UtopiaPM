//
// Created by nam on 29.09.2025.
//

#include "parse_ubuild.h"

#include <filesystem>

#include "serialize.h"
#include <fstream>
#include <iostream>
#include <string>

std::pair<int,Ubuild> parse_ubuild(const std::filesystem::path& pkgPath) {
    std::ifstream is(pkgPath.string()+"/ubuild.json");
    if (!is.is_open()) {
        std::cerr << "\x1b[31;1mError: \x1b[39mCan't open ubuild.json\x1b[0m" << std::endl;
        Ubuild empty{};
        std::pair<int, Ubuild> result = {-1, empty};
        return result;
    }
    std::string jsonString;
    std::string line;
    while (getline(is,line)) {
        jsonString += line + '\n';
    }
    const Ubuild parsed_ubuild = serialize_ubuild(jsonString);
    std::pair<int, Ubuild> result = {0, parsed_ubuild};
    return result;
}
