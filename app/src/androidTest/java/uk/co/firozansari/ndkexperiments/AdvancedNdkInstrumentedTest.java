package uk.co.firozansari.ndkexperiments;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Color;

import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicLong;

import uk.co.firozansari.ndkexperiments.jni.AdvancedNdkExamples;
import uk.co.firozansari.ndkexperiments.jni.AsyncWorkCallback;

@RunWith(AndroidJUnit4.class)
public class AdvancedNdkInstrumentedTest {

    @Test
    public void dynamicRegistration_reportsNativeEnvironmentInfo() {
        String info = AdvancedNdkExamples.getNativeEnvironmentInfo();
        assertNotNull(info);
        assertTrue(info.contains("ABI="));
        assertTrue(info.contains("RegisterNatives"));
    }

    @Test
    public void parallelRangeSum_matchesClosedFormAcrossThreads() {
        long limit = 250_000L;
        long expected = limit * (limit + 1L) / 2L;
        assertEquals(expected, AdvancedNdkExamples.parallelRangeSum(limit, 1));
        assertEquals(expected, AdvancedNdkExamples.parallelRangeSum(limit, 4));
    }

    @Test
    public void startAsyncNativeWork_attachesNativeThreadAndDeliversCallbacks() throws Exception {
        CountDownLatch latch = new CountDownLatch(1);
        List<Integer> progressList = Collections.synchronizedList(new ArrayList<>());
        AtomicLong resultChecksum = new AtomicLong(-1L);

        AdvancedNdkExamples.startAsyncNativeWork(4, 10, new AsyncWorkCallback() {
            @Override
            public void onProgress(int percent, String status) {
                progressList.add(percent);
            }

            @Override
            public void onComplete(long checksum) {
                resultChecksum.set(checksum);
                latch.countDown();
            }
        });

        assertTrue("Timed out waiting for native std::thread callback",
                latch.await(5, TimeUnit.SECONDS));
        assertEquals(List.of(25, 50, 75, 100), progressList);
        // 1^2 + 2^2 + 3^2 + 4^2 = 30
        assertEquals(30L, resultChecksum.get());
    }

    @Test
    public void readAssetText_readsBundledAssetDirectlyInCpp() {
        Context context = InstrumentationRegistry.getInstrumentation().getTargetContext();
        String content = AdvancedNdkExamples.readAssetText(context.getAssets(), "ndk_sample.txt");
        assertTrue(content.contains("Android NDK AAssetManager Demo"));
    }

    @Test
    public void applyBitmapFilter_processesArgb8888PixelsInPlace() {
        Bitmap bmp = Bitmap.createBitmap(4, 4, Bitmap.Config.ARGB_8888);
        bmp.eraseColor(Color.rgb(200, 100, 50));

        long micros = AdvancedNdkExamples.applyBitmapFilter(
                bmp, AdvancedNdkExamples.FILTER_GRAYSCALE);
        assertTrue(micros >= 0L);

        int pixel = bmp.getPixel(0, 0);
        int r = Color.red(pixel);
        int g = Color.green(pixel);
        int b = Color.blue(pixel);
        assertEquals(r, g);
        assertEquals(g, b);
        assertEquals(255, Color.alpha(pixel));

        // Invert pure red -> cyan
        bmp.eraseColor(Color.rgb(255, 0, 0));
        AdvancedNdkExamples.applyBitmapFilter(bmp, AdvancedNdkExamples.FILTER_INVERT);
        int inverted = bmp.getPixel(1, 1);
        assertEquals(0, Color.red(inverted));
        assertEquals(255, Color.green(inverted));
        assertEquals(255, Color.blue(inverted));

        bmp.recycle();
    }
}
