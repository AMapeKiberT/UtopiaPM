//
// Created by amapekibert on 9/25/25.
//

#include <iostream>
#include "download.h"
#include "decompress.h"

int install_func() {
    // downloading:
    int download_result = downloading();
    if (download_result != 0) {
        std::cerr << "Download failed" << std::endl;
        return 1;
    }

    std::cout << "Download completed, starting decompression..." << std::endl;

    // unpacking:
    int decompress_result = decompress();
    if (decompress_result != 0) {
        std::cerr << "Decompression failed" << std::endl;
        return 1;
    }

    std::cout << "Installation completed successfully!" << std::endl;
    return 0;
}