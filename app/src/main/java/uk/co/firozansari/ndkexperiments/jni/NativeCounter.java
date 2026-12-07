package uk.co.firozansari.ndkexperiments.jni;

import java.util.concurrent.atomic.AtomicLong;

/**
 * Tier 2 (Intermediate) Native Handle Pattern.
 *
 * Wraps a heap-allocated C++ {@code ndk_guide::NativeCounter} instance behind an opaque
 * 64-bit pointer ({@code jlong}) and implements {@link AutoCloseable} for deterministic
 * resource cleanup without relying on deprecated Java finalizers.
 */
public final class NativeCounter implements AutoCloseable {

    static {
        NativeLibraryLoader.ensureLoaded();
    }

    private final AtomicLong nativeHandle;

    public NativeCounter(long initialValue) {
        long handle = nativeCreate(initialValue);
        if (handle == 0L) {
            throw new IllegalStateException("Failed to allocate native counter");
        }
        this.nativeHandle = new AtomicLong(handle);
    }

    public NativeCounter() {
        this(0L);
    }

    public long increment() {
        return nativeIncrement(requireOpenHandle());
    }

    public long add(long delta) {
        return nativeAdd(requireOpenHandle(), delta);
    }

    public long getValue() {
        return nativeGetValue(requireOpenHandle());
    }

    public void reset(long newValue) {
        nativeReset(requireOpenHandle(), newValue);
    }

    public boolean isClosed() {
        return nativeHandle.get() == 0L;
    }

    @Override
    public void close() {
        long handle = nativeHandle.getAndSet(0L);
        if (handle != 0L) {
            nativeDestroy(handle);
        }
    }

    private long requireOpenHandle() {
        long handle = nativeHandle.get();
        if (handle == 0L) {
            throw new IllegalStateException("NativeCounter has already been closed");
        }
        return handle;
    }

    private static native long nativeCreate(long initialValue);

    private static native long nativeIncrement(long handle);

    private static native long nativeAdd(long handle, long delta);

    private static native long nativeGetValue(long handle);

    private static native void nativeReset(long handle, long newValue);

    private static native void nativeDestroy(long handle);
}
