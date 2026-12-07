#include <jni.h>
#include <stdexcept>
#include <string>

#include "../core/ndk_core.h"
#include "jni_helpers.h"

/**
 * TIER 1: BASIC JNI EXAMPLES (Static Registration)
 *
 * Static JNI functions use the naming convention:
 *   Java_<package_with_underscores>_<ClassName>_<methodName>
 *
 * `extern "C"` disables C++ name mangling so ART's dynamic linker (`dlsym`) can resolve
 * the exact symbol name at runtime.
 */

extern "C" {

JNIEXPORT jstring JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_BasicNdkExamples_getGreeting(
    JNIEnv* env,
    jclass /* clazz */,
    jstring name) {
    // Note: The original version of this repo used a fixed char msg[60] + strcat(),
    // which causes a stack buffer overflow for inputs > 53 bytes.
    // Using ScopedUtfChars + std::string completely eliminates buffer overflows and leaks.
    ndk_jni::ScopedUtfChars utfName(env, name);
    const std::string greeting = ndk_guide::buildGreeting(utfName.toString());
    LOGD("BasicNdkExamples.getGreeting -> %s", greeting.c_str());
    return env->NewStringUTF(greeting.c_str());
}

JNIEXPORT jlong JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_BasicNdkExamples_add(
    JNIEnv* /* env */,
    jclass /* clazz */,
    jint a,
    jint b) {
    return static_cast<jlong>(ndk_guide::safeAdd(a, b));
}

JNIEXPORT jlong JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_BasicNdkExamples_fibonacci(
    JNIEnv* env,
    jclass /* clazz */,
    jint n) {
    try {
        return static_cast<jlong>(ndk_guide::fibonacci(n));
    } catch (const std::invalid_argument& e) {
        ndk_jni::throwIllegalArgument(env, e.what());
        return 0;
    } catch (const std::overflow_error& e) {
        ndk_jni::throwArithmetic(env, e.what());
        return 0;
    }
}

JNIEXPORT jstring JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_BasicNdkExamples_getDemoEncodedKey(
    JNIEnv* env,
    jclass /* clazz */) {
    // EDUCATIONAL NOTE: Storing a Base64 string in a native .so library is ONLY light obfuscation.
    // Anyone can extract it with `strings libnative-lib.so`. See docs/02-basic-jni.md for real
    // secret-management practices (Android Keystore, Play Integrity, server-side tokens).
    return env->NewStringUTF("TmF0aXZlNWVjcmV0UEBzc3cwcmQy");
}

}  // extern "C"
