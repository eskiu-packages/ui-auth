// <auth> on Android: the sign-in page in a Custom Tab of the person's browser, which comes back
// to the app as a link, and BiometricPrompt. auth.c calls these on the UI thread.
package org.eskiu.auth;

import android.app.Activity;
import android.app.Application;
import android.app.KeyguardManager;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.hardware.biometrics.BiometricManager;
import android.hardware.biometrics.BiometricPrompt;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.CancellationSignal;
import org.eskiu.ui.UiActivity;

public final class EskiuAuth {
    // The browser is open, and the app went behind it.
    private static boolean waiting, left, watching;

    public static void setup() {}

    private static void watch(Application app) {
        if (watching) return;
        watching = true;
        app.registerActivityLifecycleCallbacks(new Application.ActivityLifecycleCallbacks() {
            public void onActivityPaused(Activity activity) { if (waiting) left = true; }
            // The link, if there is one, reached the app before this; without one, the person
            // came back by themselves.
            public void onActivityResumed(Activity activity) {
                if (!waiting || !left) return;
                waiting = left = false;
                UiActivity.emit("auth", "cancelled");
            }
            public void onActivityCreated(Activity activity, Bundle state) {}
            public void onActivityStarted(Activity activity) {}
            public void onActivityStopped(Activity activity) {}
            public void onActivitySaveInstanceState(Activity activity, Bundle state) {}
            public void onActivityDestroyed(Activity activity) {}
        });
    }

    public static void open(String url) {
        UiActivity activity = UiActivity.current();
        if (activity == null) { UiActivity.emit("auth", "error the app is closing"); return; }
        watch(activity.getApplication());
        Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
        intent.addCategory(Intent.CATEGORY_BROWSABLE);
        // What makes it a Custom Tab, in the browsers that have them; the rest open it whole.
        Bundle extras = new Bundle();
        extras.putBinder("android.support.customtabs.extra.SESSION", null);
        intent.putExtras(extras);
        waiting = true;
        left = false;
        try { activity.startActivity(intent); } catch (RuntimeException error) {
            waiting = false;
            UiActivity.emit("auth", "error there is no browser");
        }
    }

    public static void cancel() { waiting = left = false; }

    private static boolean has(Context context, String feature) { return context.getPackageManager().hasSystemFeature(feature); }

    public static int kind() {
        Context context = UiActivity.current();
        if (context == null || Build.VERSION.SDK_INT < 28) return 0;
        if (Build.VERSION.SDK_INT >= 29) {
            BiometricManager manager = context.getSystemService(BiometricManager.class);
            int can = Build.VERSION.SDK_INT >= 30 ? manager.canAuthenticate(BiometricManager.Authenticators.BIOMETRIC_WEAK) : manager.canAuthenticate();
            if (can != BiometricManager.BIOMETRIC_SUCCESS) return 0;
        }
        boolean finger = has(context, PackageManager.FEATURE_FINGERPRINT);
        // Android 9 does not say whether one is set up: asking does.
        if (Build.VERSION.SDK_INT < 29) return finger ? 1 : 0;
        boolean face = has(context, "android.hardware.biometrics.face"), iris = has(context, "android.hardware.biometrics.iris");
        return finger && !face && !iris ? 1 : face && !finger && !iris ? 2 : 3;
    }

    private static void tell(String word) { UiActivity.emit("biometric", word); }

    public static void check(String reason, boolean passcode) {
        UiActivity activity = UiActivity.current();
        if (activity == null) { tell("failed"); return; }
        boolean lock = passcode && activity.getSystemService(KeyguardManager.class).isDeviceSecure();
        if (Build.VERSION.SDK_INT < 28 || (kind() == 0 && !(lock && Build.VERSION.SDK_INT >= 29))) { tell("unavailable"); return; }
        BiometricPrompt.Builder builder = new BiometricPrompt.Builder(activity).setTitle(reason);
        if (lock && Build.VERSION.SDK_INT >= 30)
            builder.setAllowedAuthenticators(BiometricManager.Authenticators.BIOMETRIC_WEAK | BiometricManager.Authenticators.DEVICE_CREDENTIAL);
        else if (lock && Build.VERSION.SDK_INT == 29) builder.setDeviceCredentialAllowed(true);
        else builder.setNegativeButton(activity.getString(android.R.string.cancel), activity.getMainExecutor(), (dialog, which) -> tell("cancelled"));
        try {
            builder.build().authenticate(new CancellationSignal(), activity.getMainExecutor(), new BiometricPrompt.AuthenticationCallback() {
                @Override public void onAuthenticationSucceeded(BiometricPrompt.AuthenticationResult result) { tell("ok"); }
                @Override public void onAuthenticationError(int code, CharSequence text) {
                    switch (code) {
                        case BiometricPrompt.BIOMETRIC_ERROR_USER_CANCELED: case BiometricPrompt.BIOMETRIC_ERROR_CANCELED: tell("cancelled"); break;
                        case BiometricPrompt.BIOMETRIC_ERROR_LOCKOUT: case BiometricPrompt.BIOMETRIC_ERROR_LOCKOUT_PERMANENT: tell("locked"); break;
                        case BiometricPrompt.BIOMETRIC_ERROR_HW_NOT_PRESENT: case BiometricPrompt.BIOMETRIC_ERROR_HW_UNAVAILABLE:
                        case BiometricPrompt.BIOMETRIC_ERROR_NO_BIOMETRICS: case BiometricPrompt.BIOMETRIC_ERROR_NO_DEVICE_CREDENTIAL: tell("unavailable"); break;
                        default: tell("failed");
                    }
                }
            });
        } catch (RuntimeException error) { tell("failed"); }
    }
}
