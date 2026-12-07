package uk.co.firozansari.ndkexperiments.jni;

import java.nio.ByteBuffer;

import uk.co.firozansari.ndkexperiments.model.StatsResult;
import uk.co.firozansari.ndkexperiments.model.UserProfile;

/**
 * Tier 2 (Intermediate) Android NDK examples:
 * arrays, Java object construction/inspection, exceptions, callbacks, and Direct ByteBuffer zero-copy I/O.
 */
public final class IntermediateNdkExamples {

    static {
        NativeLibraryLoader.ensureLoaded();
    }

    private IntermediateNdkExamples() {}

    /**
     * Computes descriptive statistics in C++ over an {@code int[]} and returns a Java {@link StatsResult}
     * constructed directly from native code.
     */
    public static native StatsResult computeStats(int[] values);

    /**
     * Reads fields from a Java {@link UserProfile} inside C++ and returns a formatted summary.
     */
    public static native String formatUserProfile(UserProfile profile);

    /**
     * Divides two integers in C++, translating division-by-zero and INT32_MIN/-1 overflow
     * into Java {@link ArithmeticException}.
     */
    public static native int safeDivide(int numerator, int denominator);

    /**
     * Executes {@code steps} iterations in C++ and invokes {@link ProgressCallback#onProgress}
     * on each step, aborting cleanly if the Java callback throws an exception.
     */
    public static native int runWithCallback(int steps, ProgressCallback callback);

    /**
     * Performs an in-place XOR transformation on a {@link ByteBuffer#allocateDirect(int)} buffer
     * with zero extra copies across the JNI boundary.
     */
    public static native int xorDirectBuffer(ByteBuffer directBuffer, int length, byte key);
}
