//
// Created by amapekibert on 9/25/25.
//

#include <filesystem>
#include <iostream>

#include "../download.h"
#include "../archive/decompress.h"
#include "../json/parse_ubuild.h"
#include "../../args.h"

int install_func() {
    for (const std::string& package : packages) {
        std::filesystem::path p(package);
        if (!p.has_relative_path()) {
            continue;
        }
        auto [first, second] = parse_ubuild(p);
        if (first != 0)
            return first;
        std::cout << second.repository << "/" << second.name << "\t" << second.version << std::endl;
        for (auto& bdep : second.build_deps) {
            std::cout << bdep << std::endl; // needs querying but for now it's going to be like this
        }
    }

    return 0;
}