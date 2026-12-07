# 04 — Advanced NDK: `JNI_OnLoad`, Native Threads, `AAssetManager` & `jnigraphics`

Files covered:
- `app/src/main/cpp/jni/jni_onload.cpp`
- `app/src/main/cpp/jni/advanced_jni.cpp`
- `app/src/main/cpp/core/image_filters.cpp`
- `app/src/main/java/uk/co/firozansari/ndkexperiments/jni/AdvancedNdkExamples.java`

---

## 1. Dynamic Registration via `JNI_OnLoad` & `RegisterNatives`

Instead of exporting brittle `Java_pkg_Class_method` symbols, `libnative-lib.so` implements `JNI_OnLoad`:

1. ART calls `JNI_OnLoad(JavaVM* vm, void*)` immediately when `System.loadLibrary("native-lib")` runs.
2. We cache the process-wide `JavaVM*` atomically so background `std::thread`s can attach later.
3. We register all methods of `AdvancedNdkExamples` using a `JNINativeMethod` table and `env->RegisterNatives(...)`.

Why production libraries prefer dynamic registration:
- **Private symbols**: combined with `-fvisibility=hidden`, native functions stay out of the exported ELF symbol table.
- **Fail-fast verification**: mismatched JNI signatures fail immediately at library load time instead of throwing `UnsatisfiedLinkError` on a rarely used code path.
- **No runtime `dlsym` lookup overhead** on first call.

---

## 2. Native Multithreading (`std::thread`) & `AttachCurrentThread`

Two golden rules of JNI threading:
1. **`JavaVM*` is process-global** — safe to share across all threads.
2. **`JNIEnv*` is thread-local** — NEVER pass a `JNIEnv*` or a local `jobject` to another thread.

In `AdvancedNdkExamples.startAsyncNativeWork(...)`:

1. **Before spawning the thread** (on the calling Java thread): promote the callback to a **`GlobalRef`** via `env->NewGlobalRef(callback)`.
2. **Inside `std::thread`**: construct `ndk_jni::ScopedJniThread(vm)`:
   - Calls `vm->GetEnv(...)`; if `JNI_EDETACHED`, calls `vm->AttachCurrentThread(&env, nullptr)`.
   - Automatically calls `vm->DetachCurrentThread()` when the scope exits.
3. **Invoke Java callbacks** (`onProgress`, `onComplete`) using the thread-local `JNIEnv*`, checking and clearing exceptions after every call.
4. **Release `GlobalRef` BEFORE detaching** (`threadEnv->DeleteGlobalRef(globalCallback)`).
5. On the Java side (`MainActivity`), marshal UI updates back to the main thread using `runOnUiThread(...)` (or `Handler` / coroutines).

> **Note on `FindClass` from attached native threads:** Threads attached via `AttachCurrentThread` use the system classloader, which only sees boot classes (`java/lang/*`), **not** your app's classes! Always obtain your app's `jclass` via `GetObjectClass(globalCallback)` or cache `GlobalRef`s to app `jclass`es during `JNI_OnLoad`.

---

## 3. Pure C++ Parallelism (`parallelRangeSum`)

When background threads perform pure math/DSP/image work without touching Java objects, you **do not need to attach them to the JVM at all**. `ndk_guide::parallelRangeSum` partitions work across `std::thread` workers, writes into non-overlapping partial sum slots (avoiding mutex contention), joins, and returns the reduced `int64_t` result cleanly.

---

## 4. Direct APK Asset Access (`AAssetManager`)

Rather than copying large shaders, ML models, or text assets into Java `byte[]` arrays first, link `android` and include `<android/asset_manager_jni.h>`:

```cpp
AAssetManager* mgr = AAssetManager_fromJava(env, javaAssetManager);
AAsset* asset = AAssetManager_open(mgr, path, AASSET_MODE_BUFFER);
// Read with AAsset_read(...) or zero-copy AAsset_getBuffer(...)
AAsset_close(asset);
```

See `readAssetText` in `advanced_jni.cpp` reading `app/src/main/assets/ndk_sample.txt`.

---

## 5. Direct Pixel Manipulation with `jnigraphics` (`AndroidBitmap`)

Link `jnigraphics` and include `<android/bitmap.h>` to read/write Android `Bitmap` pixel memory directly in C++ without allocating extra pixel arrays:

```cpp
AndroidBitmapInfo info{};
AndroidBitmap_getInfo(env, bitmap, &info);
void* pixels = nullptr;
AndroidBitmap_lockPixels(env, bitmap, &pixels);
// Process pixels in-place...
AndroidBitmap_unlockPixels(env, bitmap);
```

### Three Critical `AndroidBitmap` Gotchas (Handled in `image_filters.cpp`)
1. **Byte order**: Java calls it `Bitmap.Config.ARGB_8888`, but in native memory (`ANDROID_BITMAP_FORMAT_RGBA_8888`), bytes are ordered **`[R, G, B, A]`** (`px[0]=R, px[1]=G, px[2]=B, px[3]=A`).
2. **Row stride (`info.stride`)**: Always advance each row by `info.stride` bytes — NOT `info.width * 4`! Hardware alignment can add padding bytes at the end of every row.
3. **Premultiplied alpha**: Android `ARGB_8888` bitmaps store premultiplied RGB channels (`R, G, B <= A`). Filters must keep output RGB channels `<= A` (e.g., invert computes `A - channel`, not `255 - channel`) to prevent rendering artifacts.

### Next Step for Maximum Throughput: SIMD (ARM NEON)
Once your filter kernel is cleanly isolated in `core/image_filters.cpp` and covered by host unit tests, you can add ARM NEON intrinsics (`<arm_neon.h>`, gated by `#if defined(__ARM_NEON)`) to process 4–16 pixels per CPU instruction while keeping the exact same scalar fallback and host test suite!
