package uk.co.firozansari.ndkexperiments;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

import androidx.test.ext.junit.runners.AndroidJUnit4;

import org.junit.Test;
import org.junit.runner.RunWith;

import uk.co.firozansari.ndkexperiments.jni.BasicNdkExamples;

@RunWith(AndroidJUnit4.class)
public class BasicNdkInstrumentedTest {

    @Test
    public void getGreeting_handlesNormalEmptyNullAndLongStrings() {
        assertEquals("Hello, Android (from C++17 NDK)!", BasicNdkExamples.getGreeting("Android"));
        assertEquals("Hello, Android NDK!", BasicNdkExamples.getGreeting(""));
        assertEquals("Hello, Android NDK!", BasicNdkExamples.getGreeting(null));

        // Regression test: old native-lib.cpp used char msg[60] + strcat() and overflowed!
        StringBuilder longInput = new StringBuilder();
        for (int i = 0; i < 200; i++) {
            longInput.append("x");
        }
        String greeting = BasicNdkExamples.getGreeting(longInput.toString());
        assertTrue(greeting.contains(longInput.toString()));
    }

    @Test
    public void add_handlesIntMaxWithoutOverflow() {
        assertEquals(42L, BasicNdkExamples.add(17, 25));
        assertEquals((long) Integer.MAX_VALUE + Integer.MAX_VALUE,
                BasicNdkExamples.add(Integer.MAX_VALUE, Integer.MAX_VALUE));
    }

    @Test
    public void fibonacci_validAndBoundaryErrors() {
        assertEquals(0L, BasicNdkExamples.fibonacci(0));
        assertEquals(1L, BasicNdkExamples.fibonacci(1));
        assertEquals(6765L, BasicNdkExamples.fibonacci(20));
        assertEquals(7540113804746346429L, BasicNdkExamples.fibonacci(92));

        try {
            BasicNdkExamples.fibonacci(-1);
            fail("Expected IllegalArgumentException for negative n");
        } catch (IllegalArgumentException expected) {
            // expected
        }

        try {
            BasicNdkExamples.fibonacci(93);
            fail("Expected ArithmeticException for n > 92");
        } catch (ArithmeticException expected) {
            // expected
        }
    }

    @Test
    public void demoKey_decodesCleanly() {
        String encoded = BasicNdkExamples.getDemoEncodedKey();
        assertEquals("Native5ecretP@ssw0rd2", Utils.decode(encoded));
    }
}
