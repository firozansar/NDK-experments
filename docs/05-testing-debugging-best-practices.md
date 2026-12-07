# 05 — Testing, Debugging, R8 Rules & Production Best Practices

Native crashes (`SIGSEGV`, `SIGABRT`) cannot be caught with Java `try/catch`. A disciplined testing and verification workflow is essential for reliable NDK apps.

---

## 1. The 3-Layer NDK Testing Pyramid

This repository implements all three layers:

| Layer | Location | Runs On | What It Verifies | Command |
| :--- | :--- | :--- | :--- | :--- |
| **1. Host C++ Unit Tests** | `native-tests/` | macOS / Linux / Windows (milliseconds) | Pure C++ algorithms, edge cases, overflow protection, thread safety, padded bitmap strides | `cmake -S native-tests -B native-tests/build && cmake --build native-tests/build && ctest --test-dir native-tests/build --output-on-failure` |
| **2. Local JVM Unit Tests** | `app/src/test/` | Host JVM (seconds) | Pure Java helpers (`Utils`), value models (`StatsResult`, `UserProfile`) | `./gradlew :app:testDebugUnitTest` |
| **3. Instrumented JNI & UI Tests** | `app/src/androidTest/` | Android Emulator / Physical Device | Real `.so` loading, `JNI_OnLoad`, static & dynamic JNI marshaling, exceptions, Direct `ByteBuffer`, `std::thread` callbacks, `AAssetManager`, `AndroidBitmap`, Espresso UI | `./gradlew :app:connectedDebugAndroidTest` |

---

## 2. Debugging & Memory Safety Tools

### CheckJNI (Enabled Automatically on Debug Builds)
ART's CheckJNI validates JNI calls at runtime and catches:
- Passing `nullptr` to `GetStringUTFChars`
- Using a `JNIEnv*` from the wrong thread
- Calling JNI functions while a Java exception is pending
- Leaking local references beyond the local ref table limit

Enable explicitly on a device via:
```bash
adb shell setprop debug.checkjni 1
```

### AddressSanitizer (ASan) / HWASan / UBSan
- For **Host C++ tests**, you can immediately compile with sanitizers on macOS/Linux:
  ```bash
  cmake -S native-tests -B native-tests/build-asan \
    -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g"
  cmake --build native-tests/build-asan
  ctest --test-dir native-tests/build-asan --output-on-failure
  ```
- On **64-bit ARM Android 14+ devices**, **HWASan** catches heap buffer overflows and use-after-free bugs with low overhead.

### Symbolicating Native Crashes (`ndk-stack`)
When a native crash prints a tombstone in `logcat`, pass it through `ndk-stack` pointing at the unstripped `.so` inside `app/build/intermediates/cmake/debug/obj/<abi>/`:

```bash
adb logcat | $ANDROID_HOME/ndk/<version>/ndk-stack \
  -sym app/build/intermediates/cxx/Debug/*/obj/arm64-v8a
```

---

## 3. R8 / ProGuard Rules (`app/proguard-rules.pro`)

When `minifyEnabled true` is active in release builds, R8 performs whole-program shrinking and obfuscation. Because R8 **cannot inspect C++ strings** passed to `FindClass`, `GetFieldID`, or `GetMethodID`, it will rename or delete classes/methods referenced only from C++ unless you keep them:

```proguard
-keepclasseswithmembernames class * {
    native <methods>;
}
-keep class uk.co.firozansari.ndkexperiments.model.** { *; }
-keep interface uk.co.firozansari.ndkexperiments.jni.** { *; }
```

Always run your instrumented test suite against a minified release/staging build before shipping!

---

## 4. Production NDK Best-Practices Checklist

- [ ] Separate pure C++ business logic (`core/`) from JNI bridge code (`jni/`).
- [ ] Wrap JNI resources in RAII guards (`ScopedUtfChars`, `ScopedLocalRef`, `ScopedIntArrayRO`, `ScopedJniThread`).
- [ ] Never let C++ exceptions escape `extern "C"` boundaries; translate them with `ThrowNew`.
- [ ] Check `env->ExceptionCheck()` after every C++ → Java callback.
- [ ] Delete local references inside loops (`ScopedLocalRef` or `PushLocalFrame`/`PopLocalFrame`).
- [ ] Never share `JNIEnv*` or local `jobject` references across threads; use `JavaVM*` + `GlobalRef` + `AttachCurrentThread`.
- [ ] Use `ByteBuffer.allocateDirect` or `AndroidBitmap_lockPixels` for large bulk data instead of copying arrays.
- [ ] Manage native C++ heap objects via `AutoCloseable` + atomic `jlong` handles (no `finalize()`).
- [ ] Hide internal symbols (`-fvisibility=hidden`) and prefer `RegisterNatives` for larger native surfaces.
- [ ] Ensure 16 KB page alignment (`-Wl,-z,max-page-size=16384`) for Android 15+ devices.
- [ ] Keep R8/ProGuard rules updated for every class, field, and method touched by JNI.
