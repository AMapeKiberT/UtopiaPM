cmake_minimum_required(VERSION 4.1)
project(upm)

set(CMAKE_CXX_STANDARD 26)

find_package(CURL REQUIRED)

add_executable(upm src/main.cpp
        src/download.cpp
        src/args.cpp
        src/args.h
        src/operations/install.cpp
        src/operations/remove.cpp
        src/hash/shasums.cpp
        src/download.h
        src/operations/install.h
        src/operations/decompress.cpp
        src/operations/decompress.h
        src/operations/remove.h
        src/hash/shasums.h
        src/hash/md5sums.cpp
        src/hash/md5sums.h)

target_link_libraries(upm ${CURL_LIBRARIES})