#include "ndk_core.h"

#include <cmath>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

int gPassed = 0;
int gFailed = 0;

void fail(const std::string& testName, const std::string& msg) {
    ++gFailed;
    std::cerr << "[FAIL] " << testName << ": " << msg << "\n";
}

#define ASSERT_TRUE(cond)                                                          \
    do {                                                                           \
        if (!(cond)) {                                                             \
            throw std::runtime_error(std::string("Assertion failed: ") + #cond);   \
        }                                                                          \
    } while (false)

#define ASSERT_EQ(expected, actual)                                                \
    do {                                                                           \
        auto _e = (expected);                                                      \
        auto _a = (actual);                                                        \
        if (!(_e == _a)) {                                                         \
            throw std::runtime_error(std::string("Expected ") + #expected +        \
                                     " == " + #actual);                            \
        }                                                                          \
    } while (false)

#define ASSERT_NEAR(expected, actual, tol)                                         \
    do {                                                                           \
        double _e = (expected);                                                    \
        double _a = (actual);                                                      \
        if (std::fabs(_e - _a) > (tol)) {                                          \
            throw std::runtime_error("Expected near values exceeded tolerance");   \
        }                                                                          \
    } while (false)

template <typename ExType, typename Fn>
void assertThrows(Fn&& fn) {
    try {
        fn();
    } catch (const ExType&) {
        return;
    }
    throw std::runtime_error("Expected exception was not thrown");
}

void runTest(const std::string& name, const std::function<void()>& fn) {
    try {
        fn();
        ++gPassed;
        std::cout << "[PASS] " << name << "\n";
    } catch (const std::exception& e) {
        fail(name, e.what());
    }
}

}  // namespace

int main() {
    using namespace ndk_guide;

    runTest("buildGreeting_handlesNormalEmptyAndLongInputs", []() {
        ASSERT_EQ(std::string("Hello, World (from C++17 NDK)!"), buildGreeting("World"));
        ASSERT_EQ(std::string("Hello, Android NDK!"), buildGreeting(""));

        // Regression test: old implementation used char msg[60] + strcat().
        const std::string longName(500, 'A');
        const std::string result = buildGreeting(longName);
        ASSERT_TRUE(result.find(longName) != std::string::npos);
    });

    runTest("safeAdd_avoidsInt32Overflow", []() {
        ASSERT_EQ(int64_t{42}, safeAdd(20, 22));
        ASSERT_EQ(int64_t{4294967294LL},
                  safeAdd(std::numeric_limits<int32_t>::max(),
                          std::numeric_limits<int32_t>::max()));
        ASSERT_EQ(int64_t{-4294967296LL},
                  safeAdd(std::numeric_limits<int32_t>::min(),
                          std::numeric_limits<int32_t>::min()));
    });

    runTest("fibonacci_computesValidValuesAndThrowsOutOfRange", []() {
        ASSERT_EQ(int64_t{0}, fibonacci(0));
        ASSERT_EQ(int64_t{1}, fibonacci(1));
        ASSERT_EQ(int64_t{55}, fibonacci(10));
        ASSERT_EQ(int64_t{6765}, fibonacci(20));
        ASSERT_EQ(int64_t{7540113804746346429LL}, fibonacci(92));

        assertThrows<std::invalid_argument>([]() { fibonacci(-1); });
        assertThrows<std::overflow_error>([]() { fibonacci(93); });
    });

    runTest("computeStats_calculatesAccurateMetrics", []() {
        const std::vector<int32_t> data = {2, 4, 4, 4, 5, 5, 7, 9};
        const ArrayStats stats = computeStats(data.data(), data.size());

        ASSERT_EQ(8, stats.count);
        ASSERT_EQ(2, stats.min);
        ASSERT_EQ(9, stats.max);
        ASSERT_EQ(int64_t{40}, stats.sum);
        ASSERT_NEAR(5.0, stats.mean, 1e-9);
        ASSERT_NEAR(2.0, stats.stdDev, 1e-9);

        assertThrows<std::invalid_argument>([]() { computeStats(nullptr, 0); });
    });

    runTest("safeDivide_validatesZeroAndOverflow", []() {
        ASSERT_EQ(5, safeDivide(20, 4));
        ASSERT_EQ(-3, safeDivide(-9, 3));
        assertThrows<std::domain_error>([]() { safeDivide(10, 0); });
        assertThrows<std::overflow_error>([]() {
            safeDivide(std::numeric_limits<int32_t>::min(), -1);
        });
    });

    runTest("formatUserSummary_formatsFields", []() {
        ASSERT_EQ(std::string("Ada (age 36, active)"), formatUserSummary("Ada", 36, true));
        ASSERT_EQ(std::string("Anonymous (age 0, inactive)"), formatUserSummary("", 0, false));
    });

    runTest("xorBufferInPlace_isSymmetricAndSafe", []() {
        std::string text = "Zero-copy DirectByteBuffer!";
        std::vector<uint8_t> buf(text.begin(), text.end());
        const std::vector<uint8_t> original = buf;

        xorBufferInPlace(buf.data(), buf.size(), 0x5A);
        ASSERT_TRUE(buf != original);

        xorBufferInPlace(buf.data(), buf.size(), 0x5A);
        ASSERT_TRUE(buf == original);

        // Zero-length is a safe no-op
        xorBufferInPlace(nullptr, 0, 0x5A);
        assertThrows<std::invalid_argument>([]() { xorBufferInPlace(nullptr, 4, 0x5A); });
    });

    runTest("nativeCounter_isThreadSafe", []() {
        NativeCounter counter(10);
        ASSERT_EQ(int64_t{10}, counter.value());
        ASSERT_EQ(int64_t{11}, counter.increment());
        ASSERT_EQ(int64_t{21}, counter.add(10));
        counter.reset(0);

        constexpr int kThreads = 4;
        constexpr int kIters = 10000;
        std::vector<std::thread> threads;
        for (int t = 0; t < kThreads; ++t) {
            threads.emplace_back([&counter]() {
                for (int i = 0; i < kIters; ++i) {
                    counter.increment();
                }
            });
        }
        for (auto& th : threads) {
            th.join();
        }
        ASSERT_EQ(int64_t{kThreads * kIters}, counter.value());
    });

    runTest("parallelRangeSum_matchesClosedFormFormula", []() {
        ASSERT_EQ(int64_t{0}, parallelRangeSum(0, 4));
        ASSERT_EQ(int64_t{1}, parallelRangeSum(1, 4));

        constexpr int64_t kLimit = 500000;
        constexpr int64_t kExpected = kLimit * (kLimit + 1) / 2;
        ASSERT_EQ(kExpected, parallelRangeSum(kLimit, 1));
        ASSERT_EQ(kExpected, parallelRangeSum(kLimit, 4));
        ASSERT_EQ(kExpected, parallelRangeSum(kLimit, 8));

        assertThrows<std::invalid_argument>([]() { parallelRangeSum(-5, 2); });
        assertThrows<std::invalid_argument>([]() { parallelRangeSum(10, 0); });
    });

    runTest("applyRgba8888Filter_grayscaleSepiaInvertAndPaddedStride", []() {
        // 2x2 image with stride = 12 bytes (width*4 = 8 bytes + 4 bytes padding per row)
        constexpr uint32_t width = 2;
        constexpr uint32_t height = 2;
        constexpr uint32_t stride = 12;

        std::vector<uint8_t> pixels(height * stride, 0xCC);  // sentinel padding bytes
        // Pixel (0,0): pure red opaque (255, 0, 0, 255)
        pixels[0] = 255; pixels[1] = 0; pixels[2] = 0; pixels[3] = 255;
        // Pixel (1,0): pure green opaque (0, 255, 0, 255)
        pixels[4] = 0; pixels[5] = 255; pixels[6] = 0; pixels[7] = 255;
        // Pixel (0,1): semi-transparent premultiplied (100, 50, 25, 128)
        pixels[12] = 100; pixels[13] = 50; pixels[14] = 25; pixels[15] = 128;
        // Pixel (1,1): white opaque (255, 255, 255, 255)
        pixels[16] = 255; pixels[17] = 255; pixels[18] = 255; pixels[19] = 255;

        // 1. Grayscale
        auto gray = pixels;
        applyRgba8888Filter(gray.data(), width, height, stride, BitmapFilter::Grayscale);
        const uint8_t expectedRedLuma = static_cast<uint8_t>((77U * 255U) >> 8U);
        ASSERT_EQ(expectedRedLuma, gray[0]);
        ASSERT_EQ(expectedRedLuma, gray[1]);
        ASSERT_EQ(expectedRedLuma, gray[2]);
        ASSERT_EQ(uint8_t{255}, gray[3]);
        // Padding bytes untouched
        ASSERT_EQ(uint8_t{0xCC}, gray[8]);
        ASSERT_EQ(uint8_t{0xCC}, gray[20]);

        // 2. Invert (respects premultiplied alpha!)
        auto inv = pixels;
        applyRgba8888Filter(inv.data(), width, height, stride, BitmapFilter::Invert);
        ASSERT_EQ(uint8_t{0}, inv[0]);
        ASSERT_EQ(uint8_t{255}, inv[1]);
        ASSERT_EQ(uint8_t{255}, inv[2]);
        ASSERT_EQ(uint8_t{255}, inv[3]);
        // Semi-transparent pixel (100, 50, 25, 128) -> (28, 78, 103, 128)
        ASSERT_EQ(uint8_t{28}, inv[12]);
        ASSERT_EQ(uint8_t{78}, inv[13]);
        ASSERT_EQ(uint8_t{103}, inv[14]);
        ASSERT_EQ(uint8_t{128}, inv[15]);

        // 3. Sepia (clamped to alpha)
        auto sep = pixels;
        applyRgba8888Filter(sep.data(), width, height, stride, BitmapFilter::Sepia);
        ASSERT_TRUE(sep[16] <= sep[19]);
        ASSERT_TRUE(sep[17] <= sep[19]);
        ASSERT_TRUE(sep[18] <= sep[19]);
        ASSERT_EQ(uint8_t{255}, sep[19]);

        // Invalid stride rejected
        assertThrows<std::invalid_argument>([&]() {
            applyRgba8888Filter(sep.data(), width, height, 4, BitmapFilter::Grayscale);
        });
    });

    std::cout << "\nHost C++ test summary: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed == 0 ? 0 : 1;
}
