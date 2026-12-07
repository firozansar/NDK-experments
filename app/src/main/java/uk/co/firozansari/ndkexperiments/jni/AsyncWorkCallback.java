package uk.co.firozansari.ndkexperiments.jni;

/**
 * Asynchronous callback invoked from a native C++ {@code std::thread} attached to the JVM.
 * Note: Implementations receive callbacks on a background thread; marshal to the UI thread if needed.
 */
public interface AsyncWorkCallback {
    void onProgress(int percent, String status);

    void onComplete(long checksum);
}
