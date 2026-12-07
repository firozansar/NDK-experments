package uk.co.firozansari.ndkexperiments.model;

import java.util.Objects;

/**
 * Simple value object whose fields are read directly in C++ via JNI
 * ({@code GetFieldID} / {@code GetObjectField} / {@code GetIntField} / {@code GetBooleanField}).
 */
public final class UserProfile {

    public final String name;
    public final int age;
    public final boolean active;

    public UserProfile(String name, int age, boolean active) {
        this.name = name != null ? name : "";
        this.age = age;
        this.active = active;
    }

    @Override
    public boolean equals(Object o) {
        if (this == o) return true;
        if (!(o instanceof UserProfile)) return false;
        UserProfile that = (UserProfile) o;
        return age == that.age && active == that.active && Objects.equals(name, that.name);
    }

    @Override
    public int hashCode() {
        return Objects.hash(name, age, active);
    }
}
