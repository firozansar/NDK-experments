# 03 — Intermediate JNI: Objects, Exceptions, Callbacks, Direct Buffers & Handles

Files covered:
- `app/src/main/cpp/jni/intermediate_jni.cpp`
- `app/src/main/java/uk/co/firozansari/ndkexperiments/jni/IntermediateNdkExamples.java`
- `app/src/main/java/uk/co/firozansari/ndkexperiments/jni/NativeCounter.java`
- `app/src/main/java/uk/co/firozansari/ndkexperiments/model/StatsResult.java`
- `app/src/main/java/uk/co/firozansari/ndkexperiments/model/UserProfile.java`

---

## 1. Primitive Arrays & Constructing Java Objects from C++

`IntermediateNdkExamples.computeStats(int[] values)` demonstrates:
1. Reading a Java `int[]` via `ScopedIntArrayRO` (`GetIntArrayElements` + `ReleaseIntArrayElements(..., JNI_ABORT)`).
   - Passing **`JNI_ABORT`** on release tells ART *not* to copy data back into the Java array if it made a temporary copy — a crucial performance optimization for read-only arrays.
2. Computing `count`, `min`, `max`, `sum`, `mean`, and `stdDev` in pure C++ (`ndk_guide::computeStats`).
3. Instantiating `StatsResult` directly from C++:

```cpp
ndk_jni::ScopedLocalRef<jclass> resultClass(
    env, env->FindClass("uk/co/firozansari/ndkexperiments/model/StatsResult"));
const jmethodID ctor = env->GetMethodID(resultClass.get(), "<init>", "(IIIJDD)V");
return env->NewObject(resultClass.get(), ctor, ...);
```

---

## 2. Reading Fields of a Java Object in C++

`formatUserProfile(UserProfile profile)` inspects Java object fields via `GetObjectClass`, `GetFieldID`, and `GetObjectField` / `GetIntField` / `GetBooleanField`.

> **Performance tip:** If you cross the JNI boundary inside a hot loop, avoid calling `FindClass` and `GetFieldID`/`GetMethodID` repeatedly — cache `jfieldID`/`jmethodID` (they remain valid as long as the class stays loaded) or pass primitive arrays / Direct `ByteBuffer`s instead.

---

## 3. Exception Handling Across the JNI Boundary

C++ exceptions **must never** propagate across `extern "C"` into ART — doing so terminates the process immediately (`SIGABRT`).

### Direction A: C++ → Java (`ThrowNew`)
Catch C++ exceptions at the JNI boundary and translate them into Java exceptions:

```cpp
try {
    return ndk_guide::safeDivide(numerator, denominator);
} catch (const std::domain_error& e) {
    ndk_jni::throwArithmetic(env, e.what());
    return 0; // Control returns to Java, which immediately throws ArithmeticException
}
```

> Important: `ThrowNew` does **not** unwind C++ stack frames — it only sets a pending exception on the `JNIEnv`. You must return promptly without invoking further JNI calls while an exception is pending.

### Direction B: Java → C++ (`ExceptionCheck`)
Whenever C++ calls back into Java (`CallVoidMethod`, `NewObject`, etc.), **always** check `env->ExceptionCheck()`:

```cpp
env->CallVoidMethod(callback, onProgress, percent, jStatus.get());
if (env->ExceptionCheck()) {
    return completed; // Let Java observe the exception (or call ExceptionClear() to swallow it)
}
```

---

## 4. Local Reference Management in Loops

ART limits the number of active JNI **local references** per native call frame (historically 512). Every `NewStringUTF`, `GetObjectField`, or `FindClass` allocates a local reference that normally lives until the native function returns.

In `runWithCallback`, creating `jstring` inside a loop wraps it in `ScopedLocalRef<jstring>` so `DeleteLocalRef` runs at the end of every iteration — supporting 10 or 10,000,000 iterations safely.

---

## 5. Zero-Copy Bulk Transfer with Direct `ByteBuffer`

Standard Java `byte[]` arrays live on the moving GC heap, so JNI often has to pin or copy them.
By contrast, `ByteBuffer.allocateDirect(size)` allocates off-heap native memory shared directly between Java and C++:

```cpp
auto* rawAddress = static_cast<uint8_t*>(env->GetDirectBufferAddress(directBuffer));
const jlong capacity = env->GetDirectBufferCapacity(directBuffer);
```

`xorDirectBuffer` transforms the buffer **in-place with zero copies** — ideal for audio buffers, camera frames, cryptography, and protocol serialization. Always verify `rawAddress != nullptr` (non-direct heap `ByteBuffer`s return `nullptr`).

---

## 6. The Native Handle Pattern (`NativeCounter` + `AutoCloseable`)

When native code owns stateful C++ objects (decoders, engines, database handles), use the **Native Handle Pattern**:

1. Allocate the C++ object on the heap (`new ndk_guide::NativeCounter(...)`) and return its pointer cast to `jlong`.
2. Store that `jlong` inside a Java `AutoCloseable` wrapper (`NativeCounter`) using `AtomicLong`.
3. Provide deterministic `close()` that atomically swaps the handle to `0` (`getAndSet(0L)`) and invokes `nativeDestroy(handle)` (`delete ptr`).
   - Double-`close()` is a safe no-op.
   - Any call after `close()` throws `IllegalStateException` instead of triggering a native use-after-free crash.
4. Prefer `try-with-resources` or Activity/ViewModel lifecycle callbacks (`onDestroy` / `onCleared`) over deprecated Java `finalize()`.
