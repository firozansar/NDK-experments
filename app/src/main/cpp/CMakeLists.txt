cmake_minimum_required(VERSION 3.22.1)

project("ndk-experiments" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 1. Pure C++17 core library (zero JNI / Android dependencies -> also built & tested on host!)
add_library(ndk_core STATIC
    core/ndk_core.cpp
    core/image_filters.cpp
)

target_include_directories(ndk_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/core
)

target_compile_options(ndk_core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -fvisibility=hidden
)

# 2. Android JNI shared library exposed to Java via System.loadLibrary("native-lib")
add_library(native-lib SHARED
    jni/jni_onload.cpp
    jni/basic_jni.cpp
    jni/intermediate_jni.cpp
    jni/advanced_jni.cpp
)

# Hide all internal symbols by default; only JNIEXPORT functions and JNI_OnLoad are exported.
target_compile_options(native-lib PRIVATE
    -Wall
    -Wextra
    -fvisibility=hidden
)

# Android 15+ (API 35) 16 KB memory page-size compatibility for 64-bit ABIs,
# plus --exclude-libs,ALL so statically linked STL/core symbols stay private inside the .so.
target_link_options(native-lib PRIVATE
    "-Wl,-z,max-page-size=16384"
    "-Wl,--exclude-libs,ALL"
)

find_library(log-lib log)
find_library(android-lib android)
find_library(jnigraphics-lib jnigraphics)

target_link_libraries(native-lib
    PRIVATE
        ndk_core
        ${android-lib}
        ${jnigraphics-lib}
        ${log-lib}
)
