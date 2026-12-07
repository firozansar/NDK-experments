#include <jni.h>

#include <cstdint>
#include <stdexcept>
#include <string>

#include "../core/ndk_core.h"
#include "jni_helpers.h"

/**
 * TIER 2: INTERMEDIATE JNI EXAMPLES
 *
 * Covers:
 * - Primitive array marshaling -> returning a newly constructed Java object (StatsResult)
 * - Reading fields from a Java object in C++ (UserProfile)
 * - Translating C++ exceptions into Java exceptions (ThrowNew) & checking Java exceptions
 * - Calling Java callback interfaces synchronously from native code
 * - Zero-copy bulk byte processing via Direct ByteBuffer (GetDirectBufferAddress)
 * - Native Handle pattern (jlong pointer to heap-allocated C++ object backed by AutoCloseable)
 */

extern "C" {

JNIEXPORT jobject JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_IntermediateNdkExamples_computeStats(
    JNIEnv* env,
    jclass /* clazz */,
    jintArray values) {
    if (values == nullptr) {
        ndk_jni::throwIllegalArgument(env, "Input int[] cannot be null");
        return nullptr;
    }

    ndk_jni::ScopedIntArrayRO array(env, values);
    if (!array.valid() || array.size() == 0) {
        ndk_jni::throwIllegalArgument(env, "Input int[] must contain at least one element");
        return nullptr;
    }

    try {
        const ndk_guide::ArrayStats stats = ndk_guide::computeStats(
            array.data(), static_cast<std::size_t>(array.size()));

        ndk_jni::ScopedLocalRef<jclass> resultClass(
            env, env->FindClass("uk/co/firozansari/ndkexperiments/model/StatsResult"));
        if (!resultClass) {
            return nullptr;  // FindClass already threw NoClassDefFoundError
        }

        // Constructor signature: (IIIJDD)V -> (int count, int min, int max, long sum, double mean, double stdDev)
        const jmethodID ctor = env->GetMethodID(resultClass.get(), "<init>", "(IIIJDD)V");
        if (ctor == nullptr) {
            return nullptr;
        }

        return env->NewObject(
            resultClass.get(),
            ctor,
            static_cast<jint>(stats.count),
            static_cast<jint>(stats.min),
            static_cast<jint>(stats.max),
            static_cast<jlong>(stats.sum),
            static_cast<jdouble>(stats.mean),
            static_cast<jdouble>(stats.stdDev));
    } catch (const std::exception& e) {
        ndk_jni::throwIllegalArgument(env, e.what());
        return nullptr;
    }
}

JNIEXPORT jstring JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_IntermediateNdkExamples_formatUserProfile(
    JNIEnv* env,
    jclass /* clazz */,
    jobject profile) {
    if (profile == nullptr) {
        ndk_jni::throwIllegalArgument(env, "UserProfile cannot be null");
        return nullptr;
    }

    ndk_jni::ScopedLocalRef<jclass> cls(env, env->GetObjectClass(profile));
    if (!cls) {
        return nullptr;
    }

    const jfieldID nameField = env->GetFieldID(cls.get(), "name", "Ljava/lang/String;");
    const jfieldID ageField = env->GetFieldID(cls.get(), "age", "I");
    const jfieldID activeField = env->GetFieldID(cls.get(), "active", "Z");
    if (nameField == nullptr || ageField == nullptr || activeField == nullptr) {
        return nullptr;  // Pending NoSuchFieldError
    }

    ndk_jni::ScopedLocalRef<jstring> nameObj(
        env, static_cast<jstring>(env->GetObjectField(profile, nameField)));
    ndk_jni::ScopedUtfChars utfName(env, nameObj.get());
    const jint age = env->GetIntField(profile, ageField);
    const jboolean active = env->GetBooleanField(profile, activeField);

    const std::string summary = ndk_guide::formatUserSummary(
        utfName.toString(), static_cast<int32_t>(age), active == JNI_TRUE);
    return env->NewStringUTF(summary.c_str());
}

JNIEXPORT jint JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_IntermediateNdkExamples_safeDivide(
    JNIEnv* env,
    jclass /* clazz */,
    jint numerator,
    jint denominator) {
    try {
        return static_cast<jint>(ndk_guide::safeDivide(numerator, denominator));
    } catch (const std::domain_error& e) {
        ndk_jni::throwArithmetic(env, e.what());
        return 0;
    } catch (const std::overflow_error& e) {
        ndk_jni::throwArithmetic(env, e.what());
        return 0;
    }
}

JNIEXPORT jint JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_IntermediateNdkExamples_runWithCallback(
    JNIEnv* env,
    jclass /* clazz */,
    jint steps,
    jobject callback) {
    if (steps <= 0) {
        ndk_jni::throwIllegalArgument(env, "steps must be > 0");
        return 0;
    }
    if (callback == nullptr) {
        ndk_jni::throwIllegalArgument(env, "ProgressCallback cannot be null");
        return 0;
    }

    ndk_jni::ScopedLocalRef<jclass> cbClass(env, env->GetObjectClass(callback));
    if (!cbClass) {
        return 0;
    }

    const jmethodID onProgress =
        env->GetMethodID(cbClass.get(), "onProgress", "(ILjava/lang/String;)V");
    if (onProgress == nullptr) {
        return 0;
    }

    jint completed = 0;
    for (jint i = 1; i <= steps; ++i) {
        const jint percent = (i * 100) / steps;
        const std::string status = "Step " + std::to_string(i) + " of " + std::to_string(steps);

        // Explicitly scope local jstring so large loops never exhaust the JNI local ref table!
        ndk_jni::ScopedLocalRef<jstring> jStatus(env, env->NewStringUTF(status.c_str()));
        env->CallVoidMethod(callback, onProgress, percent, jStatus.get());

        // Always check for Java exceptions after calling back into Java!
        if (env->ExceptionCheck()) {
            LOGW("Java callback threw an exception at step %d; aborting native loop.", i);
            return completed;
        }
        completed = i;
    }
    return completed;
}

JNIEXPORT jint JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_IntermediateNdkExamples_xorDirectBuffer(
    JNIEnv* env,
    jclass /* clazz */,
    jobject directBuffer,
    jint length,
    jbyte key) {
    if (directBuffer == nullptr) {
        ndk_jni::throwIllegalArgument(env, "ByteBuffer cannot be null");
        return 0;
    }

    auto* rawAddress = static_cast<uint8_t*>(env->GetDirectBufferAddress(directBuffer));
    const jlong capacity = env->GetDirectBufferCapacity(directBuffer);
    if (rawAddress == nullptr || capacity < 0) {
        ndk_jni::throwIllegalArgument(
            env, "ByteBuffer must be allocated with ByteBuffer.allocateDirect()");
        return 0;
    }
    if (length < 0 || static_cast<jlong>(length) > capacity) {
        ndk_jni::throwIllegalArgument(env, "length must be between 0 and buffer capacity");
        return 0;
    }

    ndk_guide::xorBufferInPlace(
        rawAddress, static_cast<std::size_t>(length), static_cast<uint8_t>(key));
    return length;
}

// --- Native Handle Pattern: NativeCounter ---

JNIEXPORT jlong JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_NativeCounter_nativeCreate(
    JNIEnv* /* env */,
    jclass /* clazz */,
    jlong initialValue) {
    auto* counter = new ndk_guide::NativeCounter(static_cast<int64_t>(initialValue));
    return reinterpret_cast<jlong>(counter);
}

JNIEXPORT jlong JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_NativeCounter_nativeIncrement(
    JNIEnv* env,
    jclass /* clazz */,
    jlong handle) {
    if (handle == 0) {
        ndk_jni::throwIllegalState(env, "NativeCounter handle is closed");
        return 0;
    }
    auto* counter = reinterpret_cast<ndk_guide::NativeCounter*>(handle);
    return static_cast<jlong>(counter->increment());
}

JNIEXPORT jlong JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_NativeCounter_nativeAdd(
    JNIEnv* env,
    jclass /* clazz */,
    jlong handle,
    jlong delta) {
    if (handle == 0) {
        ndk_jni::throwIllegalState(env, "NativeCounter handle is closed");
        return 0;
    }
    auto* counter = reinterpret_cast<ndk_guide::NativeCounter*>(handle);
    return static_cast<jlong>(counter->add(static_cast<int64_t>(delta)));
}

JNIEXPORT jlong JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_NativeCounter_nativeGetValue(
    JNIEnv* env,
    jclass /* clazz */,
    jlong handle) {
    if (handle == 0) {
        ndk_jni::throwIllegalState(env, "NativeCounter handle is closed");
        return 0;
    }
    const auto* counter = reinterpret_cast<const ndk_guide::NativeCounter*>(handle);
    return static_cast<jlong>(counter->value());
}

JNIEXPORT void JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_NativeCounter_nativeReset(
    JNIEnv* env,
    jclass /* clazz */,
    jlong handle,
    jlong newValue) {
    if (handle == 0) {
        ndk_jni::throwIllegalState(env, "NativeCounter handle is closed");
        return;
    }
    auto* counter = reinterpret_cast<ndk_guide::NativeCounter*>(handle);
    counter->reset(static_cast<int64_t>(newValue));
}

JNIEXPORT void JNICALL
Java_uk_co_firozansari_ndkexperiments_jni_NativeCounter_nativeDestroy(
    JNIEnv* /* env */,
    jclass /* clazz */,
    jlong handle) {
    if (handle == 0) {
        return;
    }
    auto* counter = reinterpret_cast<ndk_guide::NativeCounter*>(handle);
    delete counter;
}

}  // extern "C"
