#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace ndk_guide {

/**
 * Pure C++17 core library with ZERO Android or JNI dependencies.
 *
 * Best practice: keep business logic, algorithms, and data processing out of JNI glue files
 * so they can be compiled and unit-tested directly on your development machine (macOS/Linux/Windows)
 * in milliseconds via CMake + CTest.
 */

// --- Tier 1: Basic ---

std::string buildGreeting(const std::string& name);

int64_t safeAdd(int32_t a, int32_t b);

/**
 * Computes Fibonacci(n) for 0 <= n <= 92 (max value fitting in signed 64-bit integer).
 * Throws std::invalid_argument if n < 0 and std::overflow_error if n > 92.
 */
int64_t fibonacci(int32_t n);

// --- Tier 2: Intermediate ---

struct ArrayStats {
    int32_t count = 0;
    int32_t min = 0;
    int32_t max = 0;
    int64_t sum = 0;
    double mean = 0.0;
    double stdDev = 0.0;
};

/**
 * Computes descriptive statistics over an integer span.
 * Throws std::invalid_argument if data is null or size == 0.
 */
ArrayStats computeStats(const int32_t* data, std::size_t size);

/**
 * Safe integer division. Throws std::domain_error on division by zero.
 */
int32_t safeDivide(int32_t numerator, int32_t denominator);

/**
 * Formats a user profile summary string.
 */
std::string formatUserSummary(const std::string& name, int32_t age, bool active);

/**
 * In-place XOR transformation on a raw byte buffer (symmetric: applying twice restores original).
 * Throws std::invalid_argument if data is null when length > 0.
 */
void xorBufferInPlace(uint8_t* data, std::size_t length, uint8_t key);

/**
 * Stateful native C++ object exposed to Java via an opaque jlong handle (Native Handle pattern).
 */
class NativeCounter {
public:
    explicit NativeCounter(int64_t initialValue = 0);

    int64_t increment();
    int64_t add(int64_t delta);
    int64_t value() const;
    void reset(int64_t newValue = 0);

private:
    std::atomic<int64_t> value_;
};

// --- Tier 3: Advanced ---

/**
 * Sums the integers [1..limit] using up to `threadCount` std::thread workers.
 * Demonstrates safe C++ multithreading and deterministic work partitioning.
 * Throws std::invalid_argument if limit < 0 or threadCount <= 0.
 */
int64_t parallelRangeSum(int64_t limit, int32_t threadCount);

enum class BitmapFilter : int32_t {
    Grayscale = 0,
    Sepia = 1,
    Invert = 2,
};

/**
 * Applies a pixel filter in-place on an RGBA_8888 pixel buffer (AndroidBitmap native byte order:
 * byte 0 = R, byte 1 = G, byte 2 = B, byte 3 = A).
 *
 * Always respects `strideBytes` (row pitch), which may exceed `width * 4` due to row alignment.
 */
void applyRgba8888Filter(uint8_t* pixels,
                         uint32_t width,
                         uint32_t height,
                         uint32_t strideBytes,
                         BitmapFilter filter);

}  // namespace ndk_guide
