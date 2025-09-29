#include <filesystem>
#include <fstream>

#include "args.h"
#include "operations/install/install.h"

int main(const int argc, char **argv) {
    if (const int result = parse_args(argc,argv); result != 0) {
        return result;
    }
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