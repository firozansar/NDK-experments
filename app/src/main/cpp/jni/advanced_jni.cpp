#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/bitmap.h>
#include <jni.h>

#include <chrono>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "../core/ndk_core.h"
#include "jni_helpers.h"

/**
 * TIER 3: ADVANCED NDK EXAMPLES (Dynamic Registration via JNI_OnLoad + RegisterNatives)
 *
 * Notice none of the native implementations below are marked JNIEXPORT or extern "C"!
 * Because we register them via env->RegisterNatives(...) in JNI_OnLoad and compile with
 * -fvisibility=hidden, their symbols stay completely private inside libnative-lib.so.
 */

namespace {

const char* currentAbiName() {
#if defined(__aarch64__)
    return "arm64-v8a";
#elif defined(__arm__)
    return "armeabi-v7a";
#elif defined(__x86_64__)
    return "x86_64";
#elif defined(__i386__)
    return "x86";
#else
    return "unknown";
#endif
}

jstring getNativeEnvironmentInfo(JNIEnv* env, jclass /* clazz */) {
    std::ostringstream info;
    info << "ABI=" << currentAbiName()
         << " | PointerSize=" << (sizeof(void*) * 8) << "-bit"
         << " | C++=" << __cplusplus
         << " | HWThreads=" << std::thread::hardware_concurrency()
         << " | RegisteredVia=JNI_OnLoad/RegisterNatives";
    return env->NewStringUTF(info.str().c_str());
}

jlong parallelRangeSum(JNIEnv* env, jclass /* clazz */, jlong limit, jint threadCount) {
    try {
        return static_cast<jlong>(
            ndk_guide::parallelRangeSum(static_cast<int64_t>(limit), static_cast<int32_t>(threadCount)));
    } catch (const std::invalid_argument& e) {
        ndk_jni::throwIllegalArgument(env, e.what());
        return 0;
    }
}

void startAsyncNativeWork(JNIEnv* env,
                          jclass /* clazz */,
                          jint steps,
                          jint stepDelayMs,
                          jobject callback) {
    if (steps <= 0) {
        ndk_jni::throwIllegalArgument(env, "steps must be > 0");
        return;
    }
    if (stepDelayMs < 0) {
        ndk_jni::throwIllegalArgument(env, "stepDelayMs must be >= 0");
        return;
    }
    if (callback == nullptr) {
        ndk_jni::throwIllegalArgument(env, "AsyncCallback cannot be null");
        return;
    }

    JavaVM* vm = ndk_jni::getCachedJavaVm();
    if (vm == nullptr) {
        ndk_jni::throwIllegalState(env, "JavaVM was not initialized in JNI_OnLoad");
        return;
    }

    // Local references CANNOT cross threads. Promote the callback to a GlobalRef before
    // moving ownership into the std::thread worker.
    jobject globalCallback = env->NewGlobalRef(callback);
    if (globalCallback == nullptr) {
        ndk_jni::throwIllegalState(env, "Failed to allocate GlobalRef for callback");
        return;
    }

    std::thread([vm, globalCallback, steps, stepDelayMs]() {
        // Attach this native C++ thread to the JVM and automatically detach on scope exit.
        ndk_jni::ScopedJniThread jniThread(vm);
        if (!jniThread.ok()) {
            LOGE("Failed to attach native worker thread to JavaVM");
            return;
        }

        JNIEnv* threadEnv = jniThread.env();
        ndk_jni::ScopedLocalRef<jclass> cbClass(threadEnv, threadEnv->GetObjectClass(globalCallback));
        const jmethodID onProgress =
            cbClass ? threadEnv->GetMethodID(cbClass.get(), "onProgress", "(ILjava/lang/String;)V")
                    : nullptr;
        const jmethodID onComplete =
            cbClass ? threadEnv->GetMethodID(cbClass.get(), "onComplete", "(J)V")
                    : nullptr;

        int64_t checksum = 0;
        if (onProgress != nullptr && onComplete != nullptr) {
            for (jint i = 1; i <= steps; ++i) {
                if (stepDelayMs > 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(stepDelayMs));
                }
                checksum += static_cast<int64_t>(i) * static_cast<int64_t>(i);
                const jint percent = (i * 100) / steps;
                const std::string msg = "Worker thread step " + std::to_string(i) + "/" +
                                        std::to_string(steps);

                ndk_jni::ScopedLocalRef<jstring> jMsg(threadEnv, threadEnv->NewStringUTF(msg.c_str()));
                threadEnv->CallVoidMethod(globalCallback, onProgress, percent, jMsg.get());
                if (threadEnv->ExceptionCheck()) {
                    threadEnv->ExceptionDescribe();
                    threadEnv->ExceptionClear();
                    break;
                }
            }

            threadEnv->CallVoidMethod(globalCallback, onComplete, static_cast<jlong>(checksum));
            if (threadEnv->ExceptionCheck()) {
                threadEnv->ExceptionDescribe();
                threadEnv->ExceptionClear();
            }
        }

        // Always release GlobalRef BEFORE DetachCurrentThread() runs in ~ScopedJniThread().
        threadEnv->DeleteGlobalRef(globalCallback);
    }).detach();
}

jstring readAssetText(JNIEnv* env,
                      jclass /* clazz */,
                      jobject javaAssetManager,
                      jstring assetPath) {
    if (javaAssetManager == nullptr) {
        ndk_jni::throwIllegalArgument(env, "AssetManager cannot be null");
        return nullptr;
    }

    ndk_jni::ScopedUtfChars utfPath(env, assetPath);
    if (!utfPath.valid() || utfPath.toString().empty()) {
        ndk_jni::throwIllegalArgument(env, "assetPath cannot be null or empty");
        return nullptr;
    }

    AAssetManager* mgr = AAssetManager_fromJava(env, javaAssetManager);
    if (mgr == nullptr) {
        ndk_jni::throwIllegalState(env, "AAssetManager_fromJava returned null");
        return nullptr;
    }

    AAsset* asset = AAssetManager_open(mgr, utfPath.c_str(), AASSET_MODE_BUFFER);
    if (asset == nullptr) {
        const std::string msg = "Unable to open asset: " + utfPath.toString();
        ndk_jni::throwIllegalArgument(env, msg.c_str());
        return nullptr;
    }

    const off_t length = AAsset_getLength(asset);
    std::string content;
    if (length > 0) {
        content.resize(static_cast<std::size_t>(length));
        const int bytesRead = AAsset_read(asset, content.data(), static_cast<std::size_t>(length));
        if (bytesRead < 0) {
            AAsset_close(asset);
            ndk_jni::throwIllegalState(env, "Failed reading asset bytes");
            return nullptr;
        }
        content.resize(static_cast<std::size_t>(bytesRead));
    }
    AAsset_close(asset);

    return env->NewStringUTF(content.c_str());
}

jlong applyBitmapFilter(JNIEnv* env,
                        jclass /* clazz */,
                        jobject bitmap,
                        jint filterMode) {
    if (bitmap == nullptr) {
        ndk_jni::throwIllegalArgument(env, "Bitmap cannot be null");
        return -1;
    }
    if (filterMode < 0 || filterMode > 2) {
        ndk_jni::throwIllegalArgument(env, "Unsupported filterMode (expected 0=Grayscale, 1=Sepia, 2=Invert)");
        return -1;
    }

    AndroidBitmapInfo info{};
    if (AndroidBitmap_getInfo(env, bitmap, &info) != ANDROID_BITMAP_RESULT_SUCCESS) {
        ndk_jni::throwIllegalArgument(env, "AndroidBitmap_getInfo failed");
        return -1;
    }
    if (info.format != ANDROID_BITMAP_FORMAT_RGBA_8888) {
        ndk_jni::throwIllegalArgument(env, "Bitmap must use Bitmap.Config.ARGB_8888");
        return -1;
    }

    void* pixels = nullptr;
    if (AndroidBitmap_lockPixels(env, bitmap, &pixels) != ANDROID_BITMAP_RESULT_SUCCESS ||
        pixels == nullptr) {
        ndk_jni::throwIllegalState(env, "AndroidBitmap_lockPixels failed");
        return -1;
    }

    const auto start = std::chrono::steady_clock::now();
    try {
        ndk_guide::applyRgba8888Filter(
            static_cast<uint8_t*>(pixels),
            info.width,
            info.height,
            info.stride,
            static_cast<ndk_guide::BitmapFilter>(filterMode));
    } catch (const std::exception& e) {
        AndroidBitmap_unlockPixels(env, bitmap);
        ndk_jni::throwIllegalArgument(env, e.what());
        return -1;
    }
    const auto end = std::chrono::steady_clock::now();

    AndroidBitmap_unlockPixels(env, bitmap);

    return static_cast<jlong>(
        std::chrono::duration_cast<std::chrono::microseconds>(end - start).count());
}

const JNINativeMethod kAdvancedMethods[] = {
    {"getNativeEnvironmentInfo", "()Ljava/lang/String;", reinterpret_cast<void*>(getNativeEnvironmentInfo)},
    {"parallelRangeSum", "(JI)J", reinterpret_cast<void*>(parallelRangeSum)},
    {"startAsyncNativeWork",
     "(IILuk/co/firozansari/ndkexperiments/jni/AsyncWorkCallback;)V",
     reinterpret_cast<void*>(startAsyncNativeWork)},
    {"readAssetText",
     "(Landroid/content/res/AssetManager;Ljava/lang/String;)Ljava/lang/String;",
     reinterpret_cast<void*>(readAssetText)},
    {"applyBitmapFilter", "(Landroid/graphics/Bitmap;I)J", reinterpret_cast<void*>(applyBitmapFilter)},
};

}  // namespace

namespace ndk_jni {

bool registerAdvancedNatives(JNIEnv* env) {
    constexpr const char* kClassName = "uk/co/firozansari/ndkexperiments/jni/AdvancedNdkExamples";
    ScopedLocalRef<jclass> clazz(env, env->FindClass(kClassName));
    if (!clazz) {
        LOGE("Failed to find class %s during JNI_OnLoad", kClassName);
        return false;
    }

    constexpr jint methodCount =
        static_cast<jint>(sizeof(kAdvancedMethods) / sizeof(kAdvancedMethods[0]));
    if (env->RegisterNatives(clazz.get(), kAdvancedMethods, methodCount) != JNI_OK) {
        LOGE("RegisterNatives failed for %s", kClassName);
        return false;
    }
    LOGI("Dynamically registered %d native methods for %s", methodCount, kClassName);
    return true;
}

}  // namespace ndk_jni
