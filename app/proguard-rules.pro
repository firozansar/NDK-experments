# ProGuard / R8 rules for Android NDK / JNI classes.
#
# When minifyEnabled = true, R8 can rename or strip classes, fields, and methods
# that are only referenced from C++ via JNI (FindClass / GetMethodID / GetFieldID).
# Always keep JNI entry points, callback interfaces, and JNI-marshaled models.

# Keep classes containing native methods and their native method names.
-keepclasseswithmembernames class * {
    native <methods>;
}

# Keep classes and members accessed from C++ via JNI reflection (FindClass / GetFieldID / GetMethodID).
-keep class uk.co.firozansari.ndkexperiments.model.** { *; }
-keep interface uk.co.firozansari.ndkexperiments.jni.** { *; }
-keep class uk.co.firozansari.ndkexperiments.jni.** {
    native <methods>;
    <init>(...);
}
