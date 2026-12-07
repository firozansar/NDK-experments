# 01 — NDK Setup, Gradle, and Modern CMake

This guide covers how the Android Gradle Plugin (AGP), CMake, and the NDK fit together in this repository.

## 1. Gradle Integration (`app/build.gradle`)

Gradle drives CMake via two `externalNativeBuild` blocks:

- **`android.externalNativeBuild.cmake`**: points Gradle at `src/main/cpp/CMakeLists.txt` and pins the CMake version (`3.22.1`).
- **`android.defaultConfig.externalNativeBuild.cmake`**: passes build arguments (STL choice, C++ flags, optional ABI filters).

```groovy
defaultConfig {
    externalNativeBuild {
        cmake {
            arguments "-DANDROID_STL=c++_static"
            cppFlags "-std=c++17"
        }
    }
}
```

### Choosing the Right C++ STL (`c++_static` vs `c++_shared`)

| STL Option | When to Use | Trade-offs |
| :--- | :--- | :--- |
| **`c++_static`** (used here) | Your app ships a **single** shared library (`libnative-lib.so`). | Smaller APK (unused STL symbols stripped), no `libc++_shared.so` packaging needed. |
| **`c++_shared`** | Your app ships **multiple** `.so` libraries that pass STL types (`std::string`, `std::vector`) or C++ exceptions across `.so` boundaries. | Prevents duplicate global/allocator state and ODR violations across multiple `.so` files. |

> **Rule of thumb:** One `.so` → `c++_static`. Two or more `.so` files using C++ → `c++_shared`.

---

## 2. Modular CMake Design (`app/src/main/cpp/CMakeLists.txt`)

We split native code into two CMake targets:

1. **`ndk_core` (`STATIC`)**: Pure C++17 (`core/ndk_core.cpp`, `core/image_filters.cpp`) with zero `<jni.h>` or `<android/...>` includes. Because it is platform-agnostic, `native-tests/CMakeLists.txt` compiles the exact same files on macOS/Linux/Windows for sub-second unit testing.
2. **`native-lib` (`SHARED`)**: The thin Android JNI bridge linked against `ndk_core`, `android`, `jnigraphics`, and `log`.

### Compiler Warnings & Symbol Visibility

```cmake
target_compile_options(native-lib PRIVATE
    -Wall
    -Wextra
    -fvisibility=hidden
)
```

- **`-fvisibility=hidden`** hides all C++ symbols by default. Only functions explicitly marked `JNIEXPORT` (static JNI entry points + `JNI_OnLoad` / `JNI_OnUnload`) are exported in the `.so` dynamic symbol table.
- **`-Wl,--exclude-libs,ALL`** prevents statically linked libraries (`ndk_core`, `libc++_static`) from re-exporting their internal symbols in the `.so` dynamic symbol table.
- Dynamically registered functions (`RegisterNatives` in `advanced_jni.cpp`) remain completely internal — reducing `.so` size, speeding up dynamic linking, and avoiding unintended symbol collisions.

---

## 3. Android 15+ 16 KB Page-Size Compatibility

Starting with Android 15 (API 35), devices can run with **16 KB memory pages** instead of 4 KB. Unaligned ELF `LOAD` segments in `.so` libraries fail to load on 16 KB devices.

In `app/src/main/cpp/CMakeLists.txt`:

```cmake
target_link_options(native-lib PRIVATE
    "-Wl,-z,max-page-size=16384"
)
```

> Note: NDK r28+ enables 16 KB alignment by default, and keeping this linker flag guarantees compatibility even when building with NDK r26/r27.

---

## 4. ABI Selection

By default, Gradle builds for `arm64-v8a`, `armeabi-v7a`, `x86_64`, and `x86`.
- For **Google Play** distribution, upload an **Android App Bundle (`.aab`)** so Play delivers only the matching ABI to each device.
- Keep `arm64-v8a` (required by Google Play) and `x86_64` (fast Intel/AMD emulators; Apple Silicon emulators use `arm64-v8a`).
