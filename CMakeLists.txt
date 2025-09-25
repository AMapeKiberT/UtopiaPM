cmake_minimum_required(VERSION 4.1)
project(upm)

set(CMAKE_CXX_STANDARD 26)

find_package(CURL REQUIRED)

add_executable(upm src/main.cpp
        src/download.cpp
        src/args.cpp
        src/args.h
        src/control.cpp
        src/control.h
        src/operations/install.cpp
        src/operations/remove.cpp
        src/operations/shasums.cpp
        src/download.h
        src/operations/install.h
        src/operations/decomprtarzstd.cpp
        src/operations/decomprtarzstd.h)

target_link_libraries(upm ${CURL_LIBRARIES})