// <auth> on Linux: signing in is src/_auth/loopback.esk. The desktops share no way to ask for a
// fingerprint, so there are no biometrics.
#include "ui_native.h"

int biometric_native_kind(void) { return 0; }

void biometric_native_check(const char *reason, int allow_passcode) {
    (void)reason; (void)allow_passcode;
    ui_native_emit("biometric", "unavailable");
}
