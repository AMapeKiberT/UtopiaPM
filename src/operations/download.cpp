//
// Created by amapekibert on 9/25/25.
//

#include <iostream>
#include <curl/curl.h>
#include <filesystem>
#include <unistd.h>
#include <pwd.h>

std::string downloadedfile;
std::string archivename;

int downloading() {
    CURL* curl = curl_easy_init();
    if (curl) {
        // parse to json soon...

        const char* site = "https://london.mirror.pkgbuild.com";
        const char* repo = "extra";
        const char* arch = "x86_64";
        const char* pkgname = "sddm";
        const char* pkgver = "0.21.0-6";

        // defining home directory
        const char* homeDir = getenv("HOME");
        if (homeDir == nullptr) {
            // if not home variable:
            struct passwd* pw = getpwuid(getuid());
            if (pw) {
                homeDir = pw->pw_dir;
            } else {
                std::cerr << "Could not determine home directory" << std::endl;
                curl_easy_cleanup(curl);
                return -1;
            }
        }



        // path to file:
        std::string filename = std::string(pkgname) + "-" + pkgver + "-" + arch + ".pkg.tar.zst";
        std::string url = std::string(site) + "/" + repo + "/os/" + arch + "/" + filename;

        std::string cache_dir = std::string(homeDir) + "/.var/cache/upm/pkg/";
        std::filesystem::create_directories(cache_dir);

        downloadedfile = cache_dir + filename;
        archivename = std::string(pkgname) + "-" + pkgver;


        // opening file:
        FILE* file = fopen(downloadedfile.c_str(), "wb");
        // downloading file:
        if (file) {
            curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);
            curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
            CURLcode res = curl_easy_perform(curl);

            if (res == CURLE_OK) {
                std::cout << "file downloaded successfully to: " << downloadedfile << std::endl;
            } else {
                std::cerr << "download failed: " << curl_easy_strerror(res) << std::endl;
                downloadedfile.clear();
            }


            fclose(file);
        } else {
            std::cerr << "Failed to open file: " << downloadedfile << std::endl;
            downloadedfile.clear();
        }
        }
        // cleaning:
        curl_easy_cleanup(curl);
        return 0;
    }
    const std::string& getDownloadedFile() {
        return downloadedfile;
    }
    const std::string& getArchiveName() {
        return archivename;
}
