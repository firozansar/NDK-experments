package uk.co.firozansari.ndkexperiments.jni;

/**
 * Tier 1 (Basic) Android NDK examples using static JNI symbol registration.
 */
public final class BasicNdkExamples {

    static {
        NativeLibraryLoader.ensureLoaded();
    }

    private BasicNdkExamples() {}

    /**
     * Safely formats a greeting in C++ using {@code std::string} and RAII UTF-8 string guards.
     */
    public static native String getGreeting(String name);

    /**
     * Adds two 32-bit integers in native C++ and returns a 64-bit result to prevent int overflow.
     */
    public static native long add(int a, int b);

    /**
     * Computes Fibonacci(n) in C++.
     * Throws {@link IllegalArgumentException} for n &lt; 0 and {@link ArithmeticException} for n &gt; 92.
     */
    public static native long fibonacci(int n);

    /**
     * Returns a Base64-encoded demo string from native code.
     * Note: Native strings are obfuscation only, NOT secure secret storage.
     */
    public static native String getDemoEncodedKey();
}
