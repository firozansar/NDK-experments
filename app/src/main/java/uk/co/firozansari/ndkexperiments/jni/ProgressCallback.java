package uk.co.firozansari.ndkexperiments.jni;

/**
 * Synchronous callback invoked from C++ during {@link IntermediateNdkExamples#runWithCallback}.
 */
public interface ProgressCallback {
    void onProgress(int percent, String status);
}
