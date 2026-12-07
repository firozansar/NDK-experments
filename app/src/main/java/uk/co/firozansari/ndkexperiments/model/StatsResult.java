package uk.co.firozansari.ndkexperiments.model;

import java.util.Locale;
import java.util.Objects;

/**
 * Immutable statistics value object instantiated directly from C++ via JNI
 * ({@code FindClass} + {@code GetMethodID("<init>")} + {@code NewObject}).
 */
public final class StatsResult {

    private final int count;
    private final int min;
    private final int max;
    private final long sum;
    private final double mean;
    private final double stdDev;

    public StatsResult(int count, int min, int max, long sum, double mean, double stdDev) {
        this.count = count;
        this.min = min;
        this.max = max;
        this.sum = sum;
        this.mean = mean;
        this.stdDev = stdDev;
    }

    public int getCount() {
        return count;
    }

    public int getMin() {
        return min;
    }

    public int getMax() {
        return max;
    }

    public long getSum() {
        return sum;
    }

    public double getMean() {
        return mean;
    }

    public double getStdDev() {
        return stdDev;
    }

    public String toDisplayString() {
        return String.format(
                Locale.US,
                "count=%d, min=%d, max=%d, sum=%d, mean=%.2f, stdDev=%.2f",
                count, min, max, sum, mean, stdDev);
    }

    @Override
    public boolean equals(Object o) {
        if (this == o) return true;
        if (!(o instanceof StatsResult)) return false;
        StatsResult that = (StatsResult) o;
        return count == that.count
                && min == that.min
                && max == that.max
                && sum == that.sum
                && Double.compare(that.mean, mean) == 0
                && Double.compare(that.stdDev, stdDev) == 0;
    }

    @Override
    public int hashCode() {
        return Objects.hash(count, min, max, sum, mean, stdDev);
    }

    @Override
    public String toString() {
        return "StatsResult{" + toDisplayString() + "}";
    }
}
