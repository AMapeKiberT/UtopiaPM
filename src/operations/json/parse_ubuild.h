//
// Created by nam on 29.09.2025.
//

#ifndef UPM_PARSE_UBUILD_H
#define UPM_PARSE_UBUILD_H
#include <filesystem>
#include <string>
#include <vector>
#include "yyjson.h"

struct Ubuild {
    std::string name;
    std::string description;
    std::string arch;
    std::string version;
    std::string repository;
    std::vector<std::string> deps;
    std::vector<std::string> opt_deps;
    std::vector<std::string> build_deps;
    std::string url;
    std::string author;
    std::string source;
    std::string type;
    std::string license;
    std::vector<std::string> build;
    std::vector<std::string> install;
    std::vector<std::string> install_root;
    Ubuild() : name("ERROR") {}
    Ubuild(
        std::string name,
        std::string description,
        std::string arch,
        std::string version,
        std::string repository,
        std::string url,
        std::string author,
        std::string source,
        std::string type,
        std::string license,
        std::vector<std::string> deps,
        std::vector<std::string> opt_deps,
        std::vector<std::string> build_deps,
        std::vector<std::string> build,
        std::vector<std::string> install,
        std::vector<std::string> install_root
    ) : name(std::move(name)),
        description(std::move(description)),
        arch(std::move(arch)),
        version(std::move(version)),
        repository(std::move(repository)),
        deps(std::move(deps)),
        opt_deps(std::move(opt_deps)),
        build_deps(std::move(build_deps)),
        url(std::move(url)),
        author(std::move(author)),
        source(std::move(source)),
        type(std::move(type)),
        license(std::move(license)),
        build(std::move(build)),
        install(std::move(install)),
        install_root(std::move(install_root)) {};
};

std::pair<int,Ubuild> parse_ubuild(const std::filesystem::path& pkgPath);

#endif //UPM_PARSE_UBUILD_H