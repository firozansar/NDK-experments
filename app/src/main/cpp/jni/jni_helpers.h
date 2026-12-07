#pragma once

#include <android/log.h>
#include <jni.h>

#include <string>

#ifndef NDK_LOG_TAG
#define NDK_LOG_TAG "NdkGuide"
#endif

#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, NDK_LOG_TAG, __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, NDK_LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, NDK_LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, NDK_LOG_TAG, __VA_ARGS__)

namespace ndk_jni {

/**
 * RAII wrapper around JNI GetStringUTFChars / ReleaseStringUTFChars.
 * Safely handles null jstring inputs and prevents memory leaks on early returns or exceptions.
 */
class ScopedUtfChars {
public:
    ScopedUtfChars(JNIEnv* env, jstring str) : env_(env), jstr_(str), chars_(nullptr) {
        if (env_ != nullptr && jstr_ != nullptr) {
            chars_ = env_->GetStringUTFChars(jstr_, nullptr);
        }
    }

    ~ScopedUtfChars() {
        if (env_ != nullptr && jstr_ != nullptr && chars_ != nullptr) {
            env_->ReleaseStringUTFChars(jstr_, chars_);
        }
    }

    ScopedUtfChars(const ScopedUtfChars&) = delete;
    ScopedUtfChars& operator=(const ScopedUtfChars&) = delete;

    const char* c_str() const { return chars_; }
    bool valid() const { return chars_ != nullptr; }
    std::string toString() const { return chars_ != nullptr ? std::string(chars_) : std::string(); }

private:
    JNIEnv* env_;
    jstring jstr_;
    const char* chars_;
};

/**
 * RAII wrapper for JNI local references (jclass, jstring, jobject, etc.).
 * Prevents overflowing Android's local reference table inside loops.
 */
template <typename T>
class ScopedLocalRef {
public:
    ScopedLocalRef(JNIEnv* env, T ref) : env_(env), ref_(ref) {}

    ~ScopedLocalRef() {
        reset();
    }

    ScopedLocalRef(const ScopedLocalRef&) = delete;
    ScopedLocalRef& operator=(const ScopedLocalRef&) = delete;

    T get() const { return ref_; }
    explicit operator bool() const { return ref_ != nullptr; }

    T release() {
        T temp = ref_;
        ref_ = nullptr;
        return temp;
    }

    void reset(T newRef = nullptr) {
        if (env_ != nullptr && ref_ != nullptr) {
            env_->DeleteLocalRef(ref_);
        }
        ref_ = newRef;
    }

private:
    JNIEnv* env_;
    T ref_;
};

/**
 * RAII wrapper for JNI GetIntArrayElements / ReleaseIntArrayElements.
 * Uses JNI_ABORT when read-only to avoid copying unchanged elements back to the JVM heap.
 */
class ScopedIntArrayRO {
public:
    ScopedIntArrayRO(JNIEnv* env, jintArray array)
        : env_(env), array_(array), elements_(nullptr), length_(0) {
        if (env_ != nullptr && array_ != nullptr) {
            length_ = env_->GetArrayLength(array_);
            elements_ = env_->GetIntArrayElements(array_, nullptr);
        }
    }

    ~ScopedIntArrayRO() {
        if (env_ != nullptr && array_ != nullptr && elements_ != nullptr) {
            env_->ReleaseIntArrayElements(array_, elements_, JNI_ABORT);
        }
    }

    ScopedIntArrayRO(const ScopedIntArrayRO&) = delete;
    ScopedIntArrayRO& operator=(const ScopedIntArrayRO&) = delete;

    const jint* data() const { return elements_; }
    jsize size() const { return length_; }
    bool valid() const { return elements_ != nullptr; }

private:
    JNIEnv* env_;
    jintArray array_;
    jint* elements_;
    jsize length_;
};

/**
 * RAII guard that attaches the current native std::thread to the JavaVM and detaches it on exit.
 * Never share a JNIEnv* across threads; always obtain one per thread via JavaVM.
 */
class ScopedJniThread {
public:
    explicit ScopedJniThread(JavaVM* vm) : vm_(vm), env_(nullptr), attached_(false) {
        if (vm_ == nullptr) {
            return;
        }
        const jint status = vm_->GetEnv(reinterpret_cast<void**>(&env_), JNI_VERSION_1_6);
        if (status == JNI_EDETACHED) {
            if (vm_->AttachCurrentThread(&env_, nullptr) == JNI_OK) {
                attached_ = true;
            } else {
                env_ = nullptr;
            }
        } else if (status != JNI_OK) {
            env_ = nullptr;
        }
    }

    ~ScopedJniThread() {
        if (attached_ && vm_ != nullptr) {
            vm_->DetachCurrentThread();
        }
    }

    ScopedJniThread(const ScopedJniThread&) = delete;
    ScopedJniThread& operator=(const ScopedJniThread&) = delete;

    JNIEnv* env() const { return env_; }
    bool ok() const { return env_ != nullptr; }

private:
    JavaVM* vm_;
    JNIEnv* env_;
    bool attached_;
};

inline void throwJavaException(JNIEnv* env, const char* className, const char* message) {
    if (env == nullptr) {
        return;
    }
    if (env->ExceptionCheck()) {
        return;  // Preserve already-pending exception
    }
    ScopedLocalRef<jclass> exClass(env, env->FindClass(className));
    if (exClass) {
        env->ThrowNew(exClass.get(), message != nullptr ? message : "Native error");
    }
}

inline void throwIllegalArgument(JNIEnv* env, const char* message) {
    throwJavaException(env, "java/lang/IllegalArgumentException", message);
}

inline void throwArithmetic(JNIEnv* env, const char* message) {
    throwJavaException(env, "java/lang/ArithmeticException", message);
}

inline void throwIllegalState(JNIEnv* env, const char* message) {
    throwJavaException(env, "java/lang/IllegalStateException", message);
}

// Shared lifecycle accessors implemented in jni_onload.cpp / advanced_jni.cpp
JavaVM* getCachedJavaVm();
bool registerAdvancedNatives(JNIEnv* env);

}  // namespace ndk_jni
