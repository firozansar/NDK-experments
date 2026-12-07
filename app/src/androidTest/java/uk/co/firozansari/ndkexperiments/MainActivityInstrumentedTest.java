package uk.co.firozansari.ndkexperiments;

import static androidx.test.espresso.Espresso.onView;
import static androidx.test.espresso.assertion.ViewAssertions.matches;
import static androidx.test.espresso.matcher.ViewMatchers.isDisplayed;
import static androidx.test.espresso.matcher.ViewMatchers.withId;
import static androidx.test.espresso.matcher.ViewMatchers.withText;
import static org.hamcrest.Matchers.containsString;
import static org.junit.Assert.assertEquals;

import android.content.Context;

import androidx.test.core.app.ActivityScenario;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.Test;
import org.junit.runner.RunWith;

@RunWith(AndroidJUnit4.class)
public class MainActivityInstrumentedTest {

    @Test
    public void useAppContext_matchesNamespace() {
        Context appContext = InstrumentationRegistry.getInstrumentation().getTargetContext();
        assertEquals("uk.co.firozansari.ndkexperiments", appContext.getPackageName());
    }

    @Test
    public void mainActivity_launchesAndDisplaysNativeOutputs() {
        try (ActivityScenario<MainActivity> scenario = ActivityScenario.launch(MainActivity.class)) {
            onView(withId(R.id.tvEnvInfo))
                    .check(matches(isDisplayed()))
                    .check(matches(withText(containsString("ABI="))));

            onView(withId(R.id.tvBasicOutput))
                    .check(matches(isDisplayed()))
                    .check(matches(withText(containsString("Hello, World (from C++17 NDK)!"))));
        }
    }
}
