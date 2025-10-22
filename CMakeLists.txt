cmake_minimum_required(VERSION 4.1)
project(upm C)

set(CMAKE_C_STANDARD 23)

find_package(CURL REQUIRED)

add_executable(
        upm
        src/main.c
)

target_link_libraries(upm ${CURL_LIBRARIES})

enable_testing()



add_test(NAME upm_tests COMMAND upm_tests)

install(TARGETS upm DESTINATION bin)
install(DIRECTORY locale/ DESTINATION share)
install(DIRECTORY DESTINATION /etc/upm)
