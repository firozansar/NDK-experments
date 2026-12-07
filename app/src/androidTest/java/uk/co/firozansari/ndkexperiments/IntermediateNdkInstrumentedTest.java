package uk.co.firozansari.ndkexperiments;

import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

import androidx.test.ext.junit.runners.AndroidJUnit4;

import org.junit.Test;
import org.junit.runner.RunWith;

import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

import uk.co.firozansari.ndkexperiments.jni.IntermediateNdkExamples;
import uk.co.firozansari.ndkexperiments.jni.NativeCounter;
import uk.co.firozansari.ndkexperiments.model.StatsResult;
import uk.co.firozansari.ndkexperiments.model.UserProfile;

@RunWith(AndroidJUnit4.class)
public class IntermediateNdkInstrumentedTest {

    @Test
    public void computeStats_returnsNativeConstructedStatsResult() {
        StatsResult stats = IntermediateNdkExamples.computeStats(new int[]{2, 4, 4, 4, 5, 5, 7, 9});
        assertEquals(8, stats.getCount());
        assertEquals(2, stats.getMin());
        assertEquals(9, stats.getMax());
        assertEquals(40L, stats.getSum());
        assertEquals(5.0, stats.getMean(), 1e-6);
        assertEquals(2.0, stats.getStdDev(), 1e-6);
    }

    @Test(expected = IllegalArgumentException.class)
    public void computeStats_emptyArray_throwsIllegalArgumentException() {
        IntermediateNdkExamples.computeStats(new int[]{});
    }

    @Test
    public void formatUserProfile_readsJavaFieldsInCpp() {
        UserProfile profile = new UserProfile("Grace Hopper", 85, true);
        assertEquals("Grace Hopper (age 85, active)",
                IntermediateNdkExamples.formatUserProfile(profile));
    }

    @Test
    public void safeDivide_throwsArithmeticExceptionOnZeroOrOverflow() {
        assertEquals(5, IntermediateNdkExamples.safeDivide(25, 5));
        try {
            IntermediateNdkExamples.safeDivide(10, 0);
            fail("Expected ArithmeticException");
        } catch (ArithmeticException expected) {
            // expected
        }
        try {
            IntermediateNdkExamples.safeDivide(Integer.MIN_VALUE, -1);
            fail("Expected ArithmeticException for INT_MIN / -1");
        } catch (ArithmeticException expected) {
            // expected
        }
    }

    @Test
    public void runWithCallback_invokesJavaCallbackAndStopsOnJavaException() {
        List<Integer> percents = new ArrayList<>();
        int completed = IntermediateNdkExamples.runWithCallback(4, (percent, status) -> {
            percents.add(percent);
            assertTrue(status.startsWith("Step "));
        });
        assertEquals(4, completed);
        assertEquals(List.of(25, 50, 75, 100), percents);

        try {
            IntermediateNdkExamples.runWithCallback(5, (percent, status) -> {
                if (percent >= 40) {
                    throw new RuntimeException("Stop early");
                }
            });
            fail("Expected RuntimeException propagated from Java callback");
        } catch (RuntimeException expected) {
            assertEquals("Stop early", expected.getMessage());
        }
    }

    @Test
    public void xorDirectBuffer_roundTripsZeroCopyAndRejectsHeapBuffer() {
        byte[] original = "Android NDK DirectByteBuffer".getBytes(StandardCharsets.UTF_8);
        ByteBuffer direct = ByteBuffer.allocateDirect(original.length);
        direct.put(original);

        assertEquals(original.length,
                IntermediateNdkExamples.xorDirectBuffer(direct, original.length, (byte) 0x3C));
        assertEquals(original.length,
                IntermediateNdkExamples.xorDirectBuffer(direct, original.length, (byte) 0x3C));

        byte[] actual = new byte[original.length];
        direct.rewind();
        direct.get(actual);
        assertArrayEquals(original, actual);

        try {
            IntermediateNdkExamples.xorDirectBuffer(ByteBuffer.allocate(8), 8, (byte) 0x01);
            fail("Expected IllegalArgumentException for non-direct heap ByteBuffer");
        } catch (IllegalArgumentException expected) {
            // expected
        }
    }

    @Test
    public void nativeCounter_managesNativeLifecycleSafely() {
        NativeCounter counter = new NativeCounter(10L);
        assertFalse(counter.isClosed());
        assertEquals(10L, counter.getValue());
        assertEquals(11L, counter.increment());
        assertEquals(21L, counter.add(10L));
        counter.reset(5L);
        assertEquals(5L, counter.getValue());

        counter.close();
        assertTrue(counter.isClosed());
        // Double-close must be a safe no-op
        counter.close();

        try {
            counter.increment();
            fail("Expected IllegalStateException after close()");
        } catch (IllegalStateException expected) {
            // expected
        }
    }
}
