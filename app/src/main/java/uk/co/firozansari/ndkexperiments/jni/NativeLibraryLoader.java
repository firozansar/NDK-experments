package uk.co.firozansari.ndkexperiments.jni;

/**
 * Single centralized native library loader so every JNI wrapper triggers
 * {@code System.loadLibrary("native-lib")} (and therefore {@code JNI_OnLoad}) exactly once.
 */
public final class NativeLibraryLoader {

    private static volatile boolean loaded = false;

    private NativeLibraryLoader() {}

    public static void ensureLoaded() {
        if (!loaded) {
            synchronized (NativeLibraryLoader.class) {
                if (!loaded) {
                    System.loadLibrary("native-lib");
                    loaded = true;
                }
            }
        }
    }
}
