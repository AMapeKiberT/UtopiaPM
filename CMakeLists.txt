cmake_minimum_required(VERSION 4.1)
project(upm C)

set(CMAKE_C_STANDARD 23)

find_package(CURL REQUIRED)

add_executable(
        upm
        src/main.c
        src/utils/init_dirs.c
        src/utils/init_dirs.h
        src/utils/args.c
        src/utils/args.h
        src/utils/locales.c
        src/utils/locales.h
)

target_link_libraries(upm ${CURL_LIBRARIES})

enable_testing()

add_executable(
        upm_tests
        src/tests/dirs/test_dirs.c
        src/utils/init_dirs.c
        src/utils/init_dirs.h
        src/tests/test.c
        src/tests/dirs/test_dirs.h)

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
