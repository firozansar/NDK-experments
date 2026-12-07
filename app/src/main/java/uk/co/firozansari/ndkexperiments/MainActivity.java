package uk.co.firozansari.ndkexperiments;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Shader;
import android.os.Bundle;

import androidx.appcompat.app.AppCompatActivity;

import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

import uk.co.firozansari.ndkexperiments.databinding.ActivityMainBinding;
import uk.co.firozansari.ndkexperiments.jni.AdvancedNdkExamples;
import uk.co.firozansari.ndkexperiments.jni.AsyncWorkCallback;
import uk.co.firozansari.ndkexperiments.jni.BasicNdkExamples;
import uk.co.firozansari.ndkexperiments.jni.IntermediateNdkExamples;
import uk.co.firozansari.ndkexperiments.jni.NativeCounter;
import uk.co.firozansari.ndkexperiments.model.StatsResult;
import uk.co.firozansari.ndkexperiments.model.UserProfile;

/**
 * Interactive showcase of Basic, Intermediate, and Advanced Android NDK patterns.
 */
public class MainActivity extends AppCompatActivity {

    private ActivityMainBinding binding;
    private NativeCounter nativeCounter;
    private Bitmap originalBitmap;
    private Bitmap activeBitmap;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        binding = ActivityMainBinding.inflate(getLayoutInflater());
        setContentView(binding.getRoot());

        nativeCounter = new NativeCounter(0L);
        originalBitmap = createSampleBitmap(360, 140);

        binding.tvEnvInfo.setText(AdvancedNdkExamples.getNativeEnvironmentInfo());

        setupBasicSection();
        setupIntermediateSection();
        setupAdvancedSection();
    }

    private void setupBasicSection() {
        runBasicDemo();
        binding.btnGreet.setOnClickListener(v -> runBasicDemo());
    }

    private void runBasicDemo() {
        String name = binding.etName.getText().toString().trim();
        String greeting = BasicNdkExamples.getGreeting(name);
        long sum = BasicNdkExamples.add(Integer.MAX_VALUE, 10);
        long fib20 = BasicNdkExamples.fibonacci(20);
        String decodedDemoKey = Utils.decode(BasicNdkExamples.getDemoEncodedKey());

        String output = String.format(
                Locale.US,
                "Greeting: %s%nadd(INT_MAX, 10) = %d%nfibonacci(20) = %d%nDemo key (obfuscation only): %s",
                greeting, sum, fib20, decodedDemoKey);
        binding.tvBasicOutput.setText(output);
    }

    private void setupIntermediateSection() {
        runIntermediateDemo();
        runDirectBufferDemo();
        updateCounterUi();

        binding.btnComputeStats.setOnClickListener(v -> runIntermediateDemo());
        binding.btnXorBuffer.setOnClickListener(v -> runDirectBufferDemo());

        binding.btnCounterInc.setOnClickListener(v -> {
            nativeCounter.increment();
            updateCounterUi();
        });
        binding.btnCounterAdd10.setOnClickListener(v -> {
            nativeCounter.add(10);
            updateCounterUi();
        });
        binding.btnCounterReset.setOnClickListener(v -> {
            nativeCounter.reset(0);
            updateCounterUi();
        });
    }

    private void runIntermediateDemo() {
        StringBuilder sb = new StringBuilder();
        try {
            int[] values = Utils.parseIntCsv(binding.etNumbers.getText().toString());
            StatsResult stats = IntermediateNdkExamples.computeStats(values);
            sb.append("StatsResult (C++ -> Java): ").append(stats.toDisplayString()).append('\n');
        } catch (IllegalArgumentException e) {
            sb.append("Stats error: ").append(e.getMessage()).append('\n');
        }

        UserProfile profile = new UserProfile("Ada Lovelace", 36, true);
        sb.append("UserProfile (Java -> C++): ")
                .append(IntermediateNdkExamples.formatUserProfile(profile))
                .append('\n');

        try {
            IntermediateNdkExamples.safeDivide(42, 0);
        } catch (ArithmeticException expected) {
            sb.append("JNI Exception caught: ")
                    .append(expected.getClass().getSimpleName())
                    .append(": ")
                    .append(expected.getMessage())
                    .append('\n');
        }

        List<String> events = new ArrayList<>();
        int completed = IntermediateNdkExamples.runWithCallback(
                3, (percent, status) -> events.add(percent + "%"));
        sb.append("Sync callback steps: ")
                .append(completed)
                .append(" ")
                .append(events);

        binding.tvIntermediateOutput.setText(sb.toString());
    }

    private void runDirectBufferDemo() {
        byte[] payload = "Zero-Copy NDK!".getBytes(StandardCharsets.UTF_8);
        ByteBuffer direct = ByteBuffer.allocateDirect(payload.length);
        direct.put(payload);

        byte xorKey = 0x5A;
        IntermediateNdkExamples.xorDirectBuffer(direct, payload.length, xorKey);
        byte[] encrypted = new byte[payload.length];
        direct.rewind();
        direct.get(encrypted);

        IntermediateNdkExamples.xorDirectBuffer(direct, payload.length, xorKey);
        byte[] restored = new byte[payload.length];
        direct.rewind();
        direct.get(restored);

        String summary = String.format(
                Locale.US,
                "DirectByteBuffer XOR (key=0x5A):%nXOR hex: %s%nRestored: %s",
                Utils.toHex(encrypted, encrypted.length),
                new String(restored, StandardCharsets.UTF_8));
        binding.tvDirectBufferOutput.setText(summary);
    }

    private void updateCounterUi() {
        binding.tvNativeCounter.setText(
                String.format(Locale.US, "NativeCounter (C++ heap handle): %d", nativeCounter.getValue()));
    }

    private void setupAdvancedSection() {
        runParallelSumDemo();

        String assetText = AdvancedNdkExamples.readAssetText(getAssets(), "ndk_sample.txt");
        binding.tvAssetOutput.setText("AAssetManager (C++):\n" + assetText.trim());

        showFilteredBitmap(-1, "Original");

        binding.btnParallelSum.setOnClickListener(v -> runParallelSumDemo());
        binding.btnAsyncWorker.setOnClickListener(v -> runAsyncWorkerDemo());
        binding.btnFilterOriginal.setOnClickListener(v -> showFilteredBitmap(-1, "Original"));
        binding.btnFilterGrayscale.setOnClickListener(
                v -> showFilteredBitmap(AdvancedNdkExamples.FILTER_GRAYSCALE, "Grayscale"));
        binding.btnFilterSepia.setOnClickListener(
                v -> showFilteredBitmap(AdvancedNdkExamples.FILTER_SEPIA, "Sepia"));
        binding.btnFilterInvert.setOnClickListener(
                v -> showFilteredBitmap(AdvancedNdkExamples.FILTER_INVERT, "Invert"));
    }

    private void runParallelSumDemo() {
        long limit = 2_000_000L;
        long t1Start = System.nanoTime();
        long singleSum = AdvancedNdkExamples.parallelRangeSum(limit, 1);
        long t1Micros = (System.nanoTime() - t1Start) / 1_000L;

        long t4Start = System.nanoTime();
        long multiSum = AdvancedNdkExamples.parallelRangeSum(limit, 4);
        long t4Micros = (System.nanoTime() - t4Start) / 1_000L;

        binding.tvParallelOutput.setText(String.format(
                Locale.US,
                "parallelRangeSum(1..%,d):%n1 thread: %d (%d us) | 4 threads: %d (%d us)",
                limit, singleSum, t1Micros, multiSum, t4Micros));
    }

    private void runAsyncWorkerDemo() {
        binding.btnAsyncWorker.setEnabled(false);
        binding.pbAsyncWork.setProgress(0);
        binding.tvAsyncStatus.setText("Starting native std::thread worker...");

        AdvancedNdkExamples.startAsyncNativeWork(5, 120, new AsyncWorkCallback() {
            @Override
            public void onProgress(int percent, String status) {
                runOnUiThread(() -> {
                    if (isDestroyed() || isFinishing()) return;
                    binding.pbAsyncWork.setProgress(percent);
                    binding.tvAsyncStatus.setText(status + " (" + percent + "%)");
                });
            }

            @Override
            public void onComplete(long checksum) {
                runOnUiThread(() -> {
                    if (isDestroyed() || isFinishing()) return;
                    binding.btnAsyncWorker.setEnabled(true);
                    binding.tvAsyncStatus.setText("Native std::thread finished! checksum=" + checksum);
                });
            }
        });
    }

    private void showFilteredBitmap(int filterMode, String label) {
        if (activeBitmap != null && !activeBitmap.isRecycled()) {
            activeBitmap.recycle();
        }
        activeBitmap = originalBitmap.copy(Bitmap.Config.ARGB_8888, true);

        if (filterMode >= 0) {
            long micros = AdvancedNdkExamples.applyBitmapFilter(activeBitmap, filterMode);
            binding.tvBitmapStatus.setText(String.format(
                    Locale.US, "jnigraphics filter=%s applied in %d us (%dx%d ARGB_8888)",
                    label, micros, activeBitmap.getWidth(), activeBitmap.getHeight()));
        } else {
            binding.tvBitmapStatus.setText(String.format(
                    Locale.US, "Original bitmap (%dx%d ARGB_8888)",
                    activeBitmap.getWidth(), activeBitmap.getHeight()));
        }
        binding.ivBitmapPreview.setImageBitmap(activeBitmap);
    }

    private static Bitmap createSampleBitmap(int width, int height) {
        Bitmap bmp = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
        Canvas canvas = new Canvas(bmp);

        Paint bgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        bgPaint.setShader(new LinearGradient(
                0, 0, width, height,
                new int[]{Color.rgb(220, 38, 38), Color.rgb(234, 179, 8),
                        Color.rgb(16, 185, 129), Color.rgb(37, 99, 235)},
                null, Shader.TileMode.CLAMP));
        canvas.drawRect(0, 0, width, height, bgPaint);

        Paint shapePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        shapePaint.setColor(Color.WHITE);
        canvas.drawCircle(width * 0.25f, height * 0.5f, height * 0.28f, shapePaint);

        shapePaint.setColor(Color.rgb(17, 24, 39));
        canvas.drawRect(width * 0.55f, height * 0.22f, width * 0.85f, height * 0.78f, shapePaint);

        return bmp;
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (nativeCounter != null) {
            nativeCounter.close();
        }
        if (activeBitmap != null && !activeBitmap.isRecycled()) {
            activeBitmap.recycle();
        }
        if (originalBitmap != null && !originalBitmap.isRecycled()) {
            originalBitmap.recycle();
        }
    }
}
