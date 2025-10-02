#include <filesystem>
#include <fstream>

#include "args.h"
#include "operations/install/install.h"

int init_dirs() {
    const char * user_c = getenv("USER");
    if (user_c == nullptr) {
        return 1;
    }
    if (const std::string username(user_c); username != "root") {
        if (!std::filesystem::exists(std::filesystem::path(std::format("/home/{}/.bin", username))))
            std::filesystem::create_directory(std::format("/home/{}/.bin", username));
        if (!std::filesystem::exists(std::filesystem::path(std::format("/home/{}/.cache/upm", username))))
            std::filesystem::create_directory(std::format("/home/{}/.cache/upm", username));
    }
    return 0;
}

int main(const int argc, char **argv) {
    if (const int init_res = init_dirs(); init_res != 0) return init_res;
    if (const int result = parse_args(argc,argv); result != 0) return result;
    if (update) {
        // update_func()
        // TODO: insert actual update function (update repository)
    }
    if (upgrade) {
        // upgrade_func()
        // TODO: insert actual upgrade function
        // TODO: (push packages that need updates for to the list of packages)
    }
    if (install) {
        install_func();
        // TODO: insert the actual install function (self-explanatory)
    }
    if (rm) {
        // remove_func()
        // TODO: insert the actual remove function
    }
    if (query) {
        // query_func()
        // okay you get it
    }
    if (install && rm) {
        // install_func()
        // remove_func()
        // So okay, amapekibert asked for this. I do not really know why
        // fine
    }
}