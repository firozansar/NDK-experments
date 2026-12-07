# Android NDK Guide & Experiments

A practical, production-oriented guide to using the **Android NDK (C++17 + CMake + JNI)** — progressing step by step from **Basic** JNI calls to **Intermediate** memory/lifecycle patterns and **Advanced** multithreading, dynamic registration, and Android platform native APIs, complete with documentation and a 3-layer test suite.

## Architecture

A core best practice in Android NDK development is **decoupling pure C++ logic from JNI glue**:

```mermaid
flowchart LR
    UI["MainActivity (ViewBinding UI)"] --> JNIWrap["Java JNI Wrappers\nBasic / Intermediate / Advanced / NativeCounter"]
    JNIWrap -->|JNI Boundary| JNIBridge["app/src/main/cpp/jni/\nRAII Helpers, RegisterNatives, Android APIs"]
    JNIBridge --> Core["app/src/main/cpp/core/\nPure C++17 (Zero JNI/Android Deps)"]
    HostTests["native-tests/\nHost C++17 Tests (CMake + CTest)"] --> Core
    JvmTests["app/src/test/\nJVM JUnit Tests"] --> UI
    InstTests["app/src/androidTest/\nOn-Device JNI & UI Tests"] --> JNIWrap
```

Why this matters:
- **Fast iteration**: `ndk_core` compiles and runs unit tests directly on macOS/Linux/Windows in milliseconds — no emulator required for algorithm changes.
- **Safer JNI**: The JNI layer stays thin and focuses on RAII marshaling, exception translation, and Android APIs.

---

## Learning Roadmap (Basic → Intermediate → Advanced)

| Tier | Topic | C++ Code | Java Code | Guide |
| :--- | :--- | :--- | :--- | :--- |
| **Setup** | Gradle, CMake, STL, `-fvisibility=hidden`, 16 KB page alignment | `CMakeLists.txt` | `app/build.gradle` | [01-setup-and-cmake.md](docs/01-setup-and-cmake.md) |
| **Basic** | Static JNI, `extern "C"`, safe `std::string`, RAII UTF-8 guards, logging, arithmetic & security note | `jni/basic_jni.cpp`, `core/ndk_core.cpp` | `BasicNdkExamples.java`, `Utils.java` | [02-basic-jni.md](docs/02-basic-jni.md) |
| **Intermediate** | Primitive arrays → Java objects, reading Java fields, JNI exceptions, sync callbacks, Direct `ByteBuffer` zero-copy, Native Handle (`AutoCloseable`) | `jni/intermediate_jni.cpp` | `IntermediateNdkExamples.java`, `NativeCounter.java`, `StatsResult.java`, `UserProfile.java` | [03-intermediate-jni.md](docs/03-intermediate-jni.md) |
| **Advanced** | `JNI_OnLoad` & `RegisterNatives`, `std::thread` + `JavaVM::AttachCurrentThread` + `GlobalRef`, parallel reduction, `AAssetManager`, `jnigraphics` (`AndroidBitmap`) | `jni/jni_onload.cpp`, `jni/advanced_jni.cpp`, `core/image_filters.cpp` | `AdvancedNdkExamples.java`, `AsyncWorkCallback.java` | [04-advanced-ndk.md](docs/04-advanced-ndk.md) |
| **Quality** | 3-layer NDK testing pyramid, CheckJNI, ASan/HWASan, crash symbolication, R8/ProGuard keep rules | `native-tests/` | `app/src/test/`, `app/src/androidTest/`, `proguard-rules.pro` | [05-testing-debugging-best-practices.md](docs/05-testing-debugging-best-practices.md) |

---

## Project Structure

```text
.
├── app/
│   ├── build.gradle                         # AGP 8.11+, CMake 3.22.1, C++17, c++_static
│   ├── proguard-rules.pro                   # R8/ProGuard keep rules for JNI & models
│   └── src/
│       ├── main/
│       │   ├── assets/ndk_sample.txt        # Bundled asset read directly in C++ via AAssetManager
│       │   ├── cpp/
│       │   │   ├── CMakeLists.txt           # Builds ndk_core (static) + native-lib (shared)
│       │   │   ├── core/                    # Pure C++17 algorithms & pixel filters
│       │   │   └── jni/                     # RAII helpers, static/dynamic JNI, JNI_OnLoad
│       │   └── java/uk/co/firozansari/ndkexperiments/
│       │       ├── MainActivity.java        # Interactive showcase of all 3 tiers
│       │       ├── Utils.java               # Pure JVM helpers
│       │       ├── jni/                     # Basic, Intermediate, NativeCounter, Advanced wrappers
│       │       └── model/                   # StatsResult, UserProfile
│       ├── test/                            # Layer 2: Fast local JVM unit tests
│       └── androidTest/                     # Layer 3: On-device JNI & Espresso UI tests
├── native-tests/                            # Layer 1: Host C++17 unit tests (CMake + CTest)
│   ├── CMakeLists.txt
│   └── ndk_core_test.cpp
└── docs/                                    # Deep-dive Android NDK guides (01 → 05)
```

---

## Prerequisites

- **Android Studio** (or JDK 17+)
- **Android SDK** (API 35) with **NDK** (r27+ recommended for 16 KB page support) and **CMake 3.22.1+**
- Optional for host C++ tests: system `clang++` / `g++` + `cmake` (or the `cmake` bundled inside `$ANDROID_HOME/cmake/3.22.1/bin`)

---

## Building & Running Tests

### 1. Run Host C++ Unit Tests (No Android Device Needed)
```bash
cmake -S native-tests -B native-tests/build
cmake --build native-tests/build
ctest --test-dir native-tests/build --output-on-failure
```

### 2. Run Local JVM Unit Tests
```bash
./gradlew :app:testDebugUnitTest
```

### 3. Build Debug APK & Native `.so` Libraries
```bash
./gradlew :app:assembleDebug :app:assembleDebugAndroidTest
```

### 4. Run On-Device / Emulator Instrumented JNI & UI Tests
With a connected device or running emulator:
```bash
./gradlew :app:connectedDebugAndroidTest
```

---

## License

See [LICENSE](LICENSE).
