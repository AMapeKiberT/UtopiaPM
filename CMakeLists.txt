cmake_minimum_required(VERSION 4.1)
project(upm C)

set(CMAKE_C_STANDARD 23)

find_package(PkgConfig REQUIRED)
find_package(CURL REQUIRED)
find_package(LibArchive REQUIRED)
pkg_check_modules(GPGME REQUIRED gpgme)
pkg_check_modules(GCRYPT REQUIRED libgcrypt)
pkg_check_modules(YYJSON REQUIRED yyjson)

add_executable(
        upm
        src/main.c
        src/utils/init_dirs.c
        src/utils/init_dirs.h
        src/utils/args.c
        src/utils/args.h
        src/utils/locales.c
        src/utils/locales.h
        src/archive/decompress.c
        src/archive/decompress.h
        src/download/download.c
        src/download/download.h
        src/install/install.c
        src/install/install.h
        src/remove/remove.c
        src/remove/remove.h
        src/query/query.c
        src/query/query.h
        src/verification/verification.c
        src/verification/verification.h
        src/json/parse_ubuild.c
        src/json/parse_ubuild.h
        src/json/serialize.c
        src/json/serialize.h
)

target_include_directories(upm PRIVATE ${GPGME_INCLUDE_DIRS} ${GCRYPT_INCLUDE_DIRS} ${YYJSON_INCLUDE_DIRS})
target_link_libraries(upm ${CURL_LIBRARIES} LibArchive::LibArchive ${GCRYPT_LIBRARIES} ${GPGME_LIBRARIES} ${YYJSON_LIBRARIES})

enable_testing()

add_executable(
        upm_tests
        src/tests/dirs/test_dirs.c
        src/utils/init_dirs.c
        src/utils/init_dirs.h
        src/tests/test.c
        src/tests/dirs/test_dirs.h
        src/archive/decompress.c
        src/archive/decompress.h
        src/download/download.c
        src/download/download.h
        src/install/install.c
        src/install/install.h
        src/remove/remove.c
        src/remove/remove.h
        src/query/query.c
        src/query/query.h
        src/verification/verification.c
        src/verification/verification.h
        src/json/parse_ubuild.c
        src/json/parse_ubuild.h
        src/json/serialize.c
        src/json/serialize.h)

target_include_directories(upm_tests PRIVATE ${GPGME_INCLUDE_DIRS} ${GCRYPT_INCLUDE_DIRS} ${YYJSON_INCLUDE_DIRS})
target_link_libraries(upm_tests ${CURL_LIBRARIES} LibArchive::LibArchive ${GCRYPT_LIBRARIES} ${GPGME_LIBRARIES} ${YYJSON_LIBRARIES})

add_test(NAME upm_tests COMMAND upm_tests)

add_custom_target(prepare_locales
    COMMAND "./compile_locales.sh"
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Compiling locales..."
)

add_dependencies(upm prepare_locales)

install(TARGETS upm DESTINATION /bin)
install(DIRECTORY locale/ DESTINATION /usr/share/locale)
install(DIRECTORY DESTINATION /etc/upm)
