package uk.co.firozansari.ndkexperiments.jni;

import android.content.res.AssetManager;
import android.graphics.Bitmap;

/**
 * Tier 3 (Advanced) Android NDK examples.
 *
 * All native methods in this class are registered dynamically in {@code JNI_OnLoad}
 * via {@code env->RegisterNatives(...)}, allowing their C++ implementations to remain
 * private ({@code -fvisibility=hidden}) inside {@code libnative-lib.so}.
 */
public final class AdvancedNdkExamples {

    public static final int FILTER_GRAYSCALE = 0;
    public static final int FILTER_SEPIA = 1;
    public static final int FILTER_INVERT = 2;

    static {
        NativeLibraryLoader.ensureLoaded();
    }

    private AdvancedNdkExamples() {}

    /**
     * Returns compile-time ABI, pointer width, C++ standard, and hardware thread count.
     */
    public static native String getNativeEnvironmentInfo();

    /**
     * Sums integers [1..limit] in parallel using native C++ {@code std::thread} workers.
     */
    public static native long parallelRangeSum(long limit, int threadCount);

    /**
     * Launches a native {@code std::thread} worker that attaches to the JVM via
     * {@code JavaVM::AttachCurrentThread} and reports progress &amp; completion via {@code callback}.
     */
    public static native void startAsyncNativeWork(
            int steps, int stepDelayMs, AsyncWorkCallback callback);

    /**
     * Reads a text asset directly from the APK's {@code assets/} folder in C++ via
     * {@code AAssetManager}.
     */
    public static native String readAssetText(AssetManager assetManager, String assetPath);

    /**
     * Applies an in-place pixel filter ({@link #FILTER_GRAYSCALE}, {@link #FILTER_SEPIA},
     * or {@link #FILTER_INVERT}) directly on an {@code ARGB_8888} {@link Bitmap} using
     * {@code jnigraphics} ({@code AndroidBitmap_lockPixels}).
     *
     * @return native processing time in microseconds.
     */
    public static native long applyBitmapFilter(Bitmap bitmap, int filterMode);
}
