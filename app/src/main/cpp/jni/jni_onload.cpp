#include <jni.h>

#include <atomic>

#include "jni_helpers.h"

namespace {
std::atomic<JavaVM*> gJavaVm{nullptr};
}  // namespace

namespace ndk_jni {

JavaVM* getCachedJavaVm() {
    return gJavaVm.load(std::memory_order_acquire);
}

}  // namespace ndk_jni

/**
 * Invoked automatically by ART when System.loadLibrary("native-lib") runs.
 *
 * Responsibilities:
 * 1. Cache the process-wide JavaVM* pointer for attaching native std::threads later.
 * 2. Dynamically register AdvancedNdkExamples methods via RegisterNatives().
 * 3. Return the required JNI version (JNI_VERSION_1_6 is the standard on Android).
 */
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* /* reserved */) {
    gJavaVm.store(vm, std::memory_order_release);

    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK || env == nullptr) {
        LOGE("JNI_OnLoad: Failed to retrieve JNIEnv");
        return JNI_ERR;
    }

    if (!ndk_jni::registerAdvancedNatives(env)) {
        return JNI_ERR;
    }

    LOGI("JNI_OnLoad completed successfully");
    return JNI_VERSION_1_6;
}

JNIEXPORT void JNICALL JNI_OnUnload(JavaVM* /* vm */, void* /* reserved */) {
    gJavaVm.store(nullptr, std::memory_order_release);
    LOGI("JNI_OnUnload completed");
}
