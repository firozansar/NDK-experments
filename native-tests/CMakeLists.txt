cmake_minimum_required(VERSION 3.20)

project("ndk-core-host-tests" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

find_package(Threads REQUIRED)

set(CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../app/src/main/cpp/core")

add_library(ndk_core_host STATIC
    "${CORE_DIR}/ndk_core.cpp"
    "${CORE_DIR}/image_filters.cpp"
)

target_include_directories(ndk_core_host PUBLIC "${CORE_DIR}")
target_compile_options(ndk_core_host PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(ndk_core_host PRIVATE Threads::Threads)

add_executable(ndk_core_tests
    ndk_core_test.cpp
)

target_compile_options(ndk_core_tests PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(ndk_core_tests PRIVATE ndk_core_host Threads::Threads)

add_test(NAME ndk_core_tests COMMAND ndk_core_tests)
