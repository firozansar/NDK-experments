package uk.co.firozansari.ndkexperiments;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotEquals;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

import uk.co.firozansari.ndkexperiments.model.StatsResult;
import uk.co.firozansari.ndkexperiments.model.UserProfile;

public class ModelTest {

    @Test
    public void statsResult_exposesFieldsAndDisplayString() {
        StatsResult a = new StatsResult(4, 1, 10, 20L, 5.0, 3.25);
        StatsResult b = new StatsResult(4, 1, 10, 20L, 5.0, 3.25);
        StatsResult c = new StatsResult(4, 1, 11, 21L, 5.25, 3.5);

        assertEquals(a, b);
        assertEquals(a.hashCode(), b.hashCode());
        assertNotEquals(a, c);
        assertEquals(4, a.getCount());
        assertEquals(1, a.getMin());
        assertEquals(10, a.getMax());
        assertEquals(20L, a.getSum());
        assertEquals(5.0, a.getMean(), 1e-9);
        assertEquals(3.25, a.getStdDev(), 1e-9);
        assertTrue(a.toDisplayString().contains("mean=5.00"));
    }

    @Test
    public void userProfile_normalizesNullName() {
        UserProfile profile = new UserProfile(null, 28, true);
        assertEquals("", profile.name);
        assertEquals(28, profile.age);
        assertTrue(profile.active);
    }
}
