# 02 — Basic JNI: Fundamentals, Safe Strings, Logging & Security

Files covered:
- `app/src/main/cpp/jni/basic_jni.cpp`
- `app/src/main/cpp/jni/jni_helpers.h`
- `app/src/main/java/uk/co/firozansari/ndkexperiments/jni/BasicNdkExamples.java`

---

## 1. How Static JNI Resolution Works

When Java declares a `native` method:

```java
package uk.co.firozansari.ndkexperiments.jni;

public final class BasicNdkExamples {
    static {
        NativeLibraryLoader.ensureLoaded(); // calls System.loadLibrary("native-lib")
    }
    public static native String getGreeting(String name);
}
```

ART resolves the C symbol using the pattern:

```text
Java_<package_with_underscores>_<ClassName>_<methodName>
```

Notice two mandatory rules:
1. **`extern "C"`**: C++ compilers mangle function names to support overloading. Wrapping static JNI functions in `extern "C"` disables name mangling so ART's `dlsym` lookup finds the exact symbol.
2. **First two parameters**:
   - `JNIEnv* env`: thread-local pointer to the JNI function table.
   - `jclass clazz` (for `static native` methods) or `jobject thiz` (for instance `native` methods).

### Kotlin Equivalent

If you call these exact same C++ functions from Kotlin, declare them inside a class or `companion object` with `@JvmStatic external fun`:

```kotlin
object BasicNdkExamples {
    init { System.loadLibrary("native-lib") }
    @JvmStatic external fun getGreeting(name: String?): String
}
```

---

## 2. Avoiding Classic C/JNI Pitfalls: Buffer Overflows & Leaks

The original `native-lib.cpp` in this repository had a classic C vulnerability:

```cpp
// UNSAFE — DO NOT USE:
const char *name = env->GetStringUTFChars(string, NULL);
char msg[60] = "Hello ";
strcat(msg, name); // Stack buffer overflow if strlen(name) >= 54!
env->ReleaseStringUTFChars(string, name);
```

What could go wrong:
1. **Stack buffer overflow** if `name` is longer than 53 bytes (instant crash or security vulnerability).
2. **Null dereference** if Java passes `null` (calling `GetStringUTFChars(nullptr, ...)` aborts under CheckJNI).
3. **Memory leak** if an early return or C++ exception skips `ReleaseStringUTFChars`.

### The Safe C++17 RAII Fix (`ScopedUtfChars` + `std::string`)

In `jni_helpers.h` + `basic_jni.cpp`:

```cpp
ndk_jni::ScopedUtfChars utfName(env, name);
const std::string greeting = ndk_guide::buildGreeting(utfName.toString());
return env->NewStringUTF(greeting.c_str());
```

`ScopedUtfChars` checks for `nullptr` before calling `GetStringUTFChars` and always releases the buffer in its destructor.

> **Modified UTF-8 Note:** JNI's `GetStringUTFChars` / `NewStringUTF` uses JVM Modified UTF-8 (MUTF-8). For ASCII and BMP Unicode this works seamlessly; for arbitrary 4-byte emoji/supplementary code points passed to strict UTF-8 libraries, prefer `GetStringChars` (UTF-16 `jchar*`) or passing `byte[]` encoded via `StandardCharsets.UTF_8`.

---

## 3. JNI Type & Signature Cheat Sheet

| Java Type | JNI Type | Signature |
| :--- | :--- | :--- |
| `boolean` | `jboolean` | `Z` |
| `byte` | `jbyte` | `B` |
| `char` | `jchar` | `C` |
| `short` | `jshort` | `S` |
| `int` | `jint` | `I` |
| `long` | `jlong` | `J` |
| `float` | `jfloat` | `F` |
| `double` | `jdouble` | `D` |
| `void` | `void` | `V` |
| `String` | `jstring` | `Ljava/lang/String;` |
| `int[]` | `jintArray` | `[I` |
| `Object` | `jobject` | `Ljava/lang/Object;` |

Method signature format: `(paramTypes)returnType`.
For example, `void onProgress(int, String)` has signature `(ILjava/lang/String;)V`.

---

## 4. Native Logging with `<android/log.h>`

Standard `printf` / `puts` goes to `/dev/null` on Android. Always link `log` in `CMakeLists.txt` and use `__android_log_print` (wrapped as `LOGD`/`LOGI`/`LOGW`/`LOGE` in `jni_helpers.h`), viewable via `adb logcat -s NdkGuide`.

---

## 5. Security Note on Native "Secret Keys"

`BasicNdkExamples.getDemoEncodedKey()` preserves the repository's original Base64 native string demo — with an important warning:

**Putting an API key or password in C++ is NOT cryptographic security.** Anyone with your APK can unzip `lib/arm64-v8a/libnative-lib.so` and run `strings` or `objdump` to read hardcoded literals in seconds.

For real production secrets:
- Keep private API credentials **on your backend server** and issue short-lived, user-scoped tokens.
- Protect client-side cryptographic keys with **Android Keystore** (hardware-backed TEE / StrongBox).
- Gate sensitive endpoints with **Play Integrity API** attestation.
