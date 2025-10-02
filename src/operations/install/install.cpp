//
// Created by amapekibert on 9/25/25.
//

#include <filesystem>
#include <iostream>
#include <unistd.h>

#include "../download.h"
#include "../archive/decompress.h"
#include "../json/parse_ubuild.h"
#include "../../args.h"

bool print_pre_install_info(const std::vector<Ubuild>& ubuild) {
    const std::string formatted = std::format("\x1b[1mPackages ({})", ubuild.size());
    std::cout << formatted << std::endl;
    for (auto& pack : ubuild) {
        std::string pkg_str = std::format("{}/{}",pack.repository,pack.name);
        std::cout << pkg_str << std::endl;
    }
    std::cout << "\nProceed? [Y/n] \x1b[0m" << std::flush;
    std::string answer;
    std::getline(std::cin, answer);
    switch (std::tolower(answer[0])) {
        case 'y':
            return true;
        case 'n':
            return false;
        default:
            break;
    }
    return answer.empty();
}

int perform_install(const std::vector<std::string>& install_cmds, std::filesystem::path dest) {
    char *current_dir = getcwd(nullptr,0);
    std::cout << "\x1b[1m-> Performing install...\x1b[0m" << std::endl;
    std::cout << "\x1b[1m-> Changing directory to " << dest << "...\x1b[0m" << std::endl;
    if (chdir(dest.c_str()) != 0) {
        std::cerr
        <<"\x1b[31;1m==> Error: \x1b[39mFailed to change directory to "<<dest
        <<"\x1b[0m"<<std::endl;
        free(current_dir); // avoid memory leak
        return 1;
    }
    for (const auto& cmd : install_cmds) {
        if (const int result = system(cmd.c_str()); result != 0) {
            std::cerr << "\x1b[31;1mError: \x1b[39mFailed to execute command\x1b[0m" << std::endl;
            return 1;
        }
    }
    if (chdir(current_dir) != 0) {
        std::cerr
        <<"\x1b[31;1mError: \x1b[39mFailed to change to original directory\x1b[0m" << std::endl;
        return 1;
    }
    std::cout << "\x1b[1m-> Package installed successfully!" << std::endl;
    free(current_dir);
    return 0;
}

int perform_build(const std::vector<std::string>& build_cmds, std::filesystem::path dest) {
    char *current_dir = getcwd(nullptr, 0);
    std::cout << "\x1b[1m-> Performing build...\x1b[0m" << std::endl;
    std::cout << "\x1b[1m-> Changing directory to " << dest << "...\x1b[0m" << std::endl;
    if (chdir(dest.c_str()) != 0) {
        std::cerr
        <<"\x1b[31;1m==> Error: \x1b[39mFailed to change directory to "<<dest
        <<"\x1b[0m"<<std::endl;
        free(current_dir); // avoid memory leak
        return 1;
    }
    for (const auto& cmd : build_cmds) {
        if (const int result = system(cmd.c_str()); result != 0) {
            std::cerr << "\x1b[31;1mError: \x1b[39mFailed to execute command\x1b[0m" << std::endl;
            return 1;
        }
    }
    if (chdir(current_dir) != 0) {
        std::cerr
        <<"\x1b[31;1mError: \x1b[39mFailed to change to original directory\x1b[0m" << std::endl;
        return 1;
    }
    free(current_dir); // Do not delete. Avoiding memory leak.
    return 0;
}

int install_func() {
    if (packages.size() < 1) {
        std::cerr
        <<"\x1b[1mNo work to do.\x1b[0m" << std::endl;
    }
    for (const std::string& package : packages) {
        std::filesystem::path p(package);
        std::string ext = p.extension().string();
        if (ext == ".zst" && p.string().ends_with(".tar.zst")) {
            auto absolute_path = std::filesystem::absolute(p);
            const char * username_c = getenv("USER");
            if (username_c == nullptr) {
                std::cerr
                <<"\x1b[31;1mError: \x1b[39mFailed to get username.\x1b[0m" << std::endl;
            }
            std::string username(username_c);
            std::vector<std::string> install_cmds;
            auto filename = absolute_path.filename().string();
            std::filesystem::path dest_path("/tmp/"+filename);
            if (username != "root")
                dest_path = std::filesystem::path(std::format("/home/{}/.cache/upm/{}", username, filename));
            const int res_decompress = decompress(
                absolute_path.string(),
                filename,
                dest_path
            );
            if (res_decompress != 0) return res_decompress;
            auto [res_parse, ubuild] = parse_ubuild(dest_path.string());
            if (res_parse != 0) return res_parse;
            if (username == "root") {
                install_cmds = ubuild.install_root;
            } else {
                install_cmds = ubuild.install;
            }
            const bool agreement = print_pre_install_info({ubuild}); //NOLINT
            if (!agreement) return 2;
            if (ubuild.type == "compile") {
                if (const int res = perform_build(ubuild.build, dest_path.string()); res != 0)
                    return res;
                perform_install(install_cmds, dest_path.string());
            };
        }
    }

    return 0;
}

