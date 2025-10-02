cmake_minimum_required(VERSION 4.1)
project(upm CXX)

set(CMAKE_CXX_STANDARD 26)

include(FetchContent)

FetchContent_Declare(
        yyjson
        GIT_REPOSITORY https://github.com/ibireme/yyjson.git
        GIT_TAG master
)

FetchContent_MakeAvailable(yyjson)

find_package(PkgConfig REQUIRED)
find_package(CURL REQUIRED)
find_package(LibArchive REQUIRED)
pkg_check_modules(GPGME REQUIRED gpgme)
pkg_check_modules(GCRYPT REQUIRED libgcrypt)

add_executable(upm
        src/main.cpp
        src/args.cpp
        src/args.h
        src/operations/download.cpp
        src/operations/download.h
        src/operations/install/install.cpp
        src/operations/remove/remove.cpp
        src/operations/install/install.h
        src/operations/archive/decompress.cpp
        src/operations/archive/decompress.h
        src/operations/json/parse_ubuild.cpp
        src/operations/json/parse_ubuild.h
        src/operations/json/serialize.cpp
        src/operations/json/serialize.h
        src/operations/verification/verification.cpp
        src/operations/verification/verification.h
)

target_include_directories(upm PRIVATE ${GPGME_INCLUDE_DIRS} ${GCRYPT_INCLUDE_DIRS})

target_link_libraries(
        upm # executable name
        # Next are packages that need to be linked
        ${CURL_LIBRARIES}
        LibArchive::LibArchive
        yyjson
        ${GCRYPT_LIBRARIES}
        ${GPGME_LIBRARIES}
)