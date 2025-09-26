cmake_minimum_required(VERSION 4.1)
project(upm CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_COMPILER "clang++")

find_package(CURL REQUIRED)
find_package(LibArchive REQUIRED)

add_executable(upm src/main.cpp
        src/args.cpp
        src/args.h
        src/operations/download.cpp
        src/operations/download.h
        src/operations/install.cpp
        src/operations/remove.cpp
        src/operations/install.h
        src/operations/decompress.cpp
        src/operations/decompress.h
        src/hash/shasums.h
        src/hash/md5sums.cpp
        src/hash/md5sums.h
        src/hash/shasums.cpp)

target_link_libraries(upm ${CURL_LIBRARIES}
        LibArchive::LibArchive)