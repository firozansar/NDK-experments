#include "ndk_core.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <sstream>
#include <thread>

namespace ndk_guide {

std::string buildGreeting(const std::string& name) {
    if (name.empty()) {
        return "Hello, Android NDK!";
    }
    return "Hello, " + name + " (from C++17 NDK)!";
}

int64_t safeAdd(int32_t a, int32_t b) {
    return static_cast<int64_t>(a) + static_cast<int64_t>(b);
}

int64_t fibonacci(int32_t n) {
    if (n < 0) {
        throw std::invalid_argument("n must be non-negative");
    }
    if (n > 92) {
        throw std::overflow_error("fibonacci(n) exceeds signed 64-bit integer range for n > 92");
    }
    if (n <= 1) {
        return n;
    }

    int64_t prev = 0;
    int64_t curr = 1;
    for (int32_t i = 2; i <= n; ++i) {
        const int64_t next = prev + curr;
        prev = curr;
        curr = next;
    }
    return curr;
}

ArrayStats computeStats(const int32_t* data, std::size_t size) {
    if (data == nullptr || size == 0) {
        throw std::invalid_argument("Input array must be non-empty");
    }

    ArrayStats stats{};
    stats.count = static_cast<int32_t>(size);
    stats.min = std::numeric_limits<int32_t>::max();
    stats.max = std::numeric_limits<int32_t>::min();
    stats.sum = 0;

    for (std::size_t i = 0; i < size; ++i) {
        const int32_t v = data[i];
        if (v < stats.min) stats.min = v;
        if (v > stats.max) stats.max = v;
        stats.sum += static_cast<int64_t>(v);
    }

    stats.mean = static_cast<double>(stats.sum) / static_cast<double>(size);

    double squaredDiffSum = 0.0;
    for (std::size_t i = 0; i < size; ++i) {
        const double diff = static_cast<double>(data[i]) - stats.mean;
        squaredDiffSum += diff * diff;
    }
    stats.stdDev = std::sqrt(squaredDiffSum / static_cast<double>(size));

    return stats;
}

int32_t safeDivide(int32_t numerator, int32_t denominator) {
    if (denominator == 0) {
        throw std::domain_error("Division by zero");
    }
    if (numerator == std::numeric_limits<int32_t>::min() && denominator == -1) {
        throw std::overflow_error("Integer overflow dividing INT32_MIN by -1");
    }
    return numerator / denominator;
}

std::string formatUserSummary(const std::string& name, int32_t age, bool active) {
    std::ostringstream out;
    out << (name.empty() ? "Anonymous" : name)
        << " (age " << age << ", " << (active ? "active" : "inactive") << ")";
    return out.str();
}

void xorBufferInPlace(uint8_t* data, std::size_t length, uint8_t key) {
    if (length == 0) {
        return;
    }
    if (data == nullptr) {
        throw std::invalid_argument("Buffer pointer cannot be null when length > 0");
    }
    for (std::size_t i = 0; i < length; ++i) {
        data[i] ^= key;
    }
}

NativeCounter::NativeCounter(int64_t initialValue) : value_(initialValue) {}

int64_t NativeCounter::increment() {
    return value_.fetch_add(1, std::memory_order_relaxed) + 1;
}

int64_t NativeCounter::add(int64_t delta) {
    return value_.fetch_add(delta, std::memory_order_relaxed) + delta;
}

int64_t NativeCounter::value() const {
    return value_.load(std::memory_order_relaxed);
}

void NativeCounter::reset(int64_t newValue) {
    value_.store(newValue, std::memory_order_relaxed);
}

int64_t parallelRangeSum(int64_t limit, int32_t threadCount) {
    if (limit < 0) {
        throw std::invalid_argument("limit must be non-negative");
    }
    if (threadCount <= 0) {
        throw std::invalid_argument("threadCount must be positive");
    }
    if (limit == 0) {
        return 0;
    }

    const int32_t clampedThreads = std::min<int32_t>(
        threadCount,
        static_cast<int32_t>(std::min<int64_t>(limit, 16))
    );

    if (clampedThreads == 1) {
        int64_t sum = 0;
        for (int64_t i = 1; i <= limit; ++i) {
            sum += i;
        }
        return sum;
    }

    std::vector<int64_t> partialSums(static_cast<std::size_t>(clampedThreads), 0);
    std::vector<std::thread> workers;
    workers.reserve(static_cast<std::size_t>(clampedThreads));

    const int64_t chunkSize = limit / clampedThreads;
    const int64_t remainder = limit % clampedThreads;

    int64_t currentStart = 1;
    for (int32_t t = 0; t < clampedThreads; ++t) {
        const int64_t count = chunkSize + (t < remainder ? 1 : 0);
        const int64_t start = currentStart;
        const int64_t end = start + count - 1;
        currentStart = end + 1;

        workers.emplace_back([start, end, &partialSums, t]() {
            int64_t localSum = 0;
            for (int64_t i = start; i <= end; ++i) {
                localSum += i;
            }
            partialSums[static_cast<std::size_t>(t)] = localSum;
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    return std::accumulate(partialSums.begin(), partialSums.end(), int64_t{0});
}

}  // namespace ndk_guide
