// <auth> on iOS and macOS (native/macos/auth.m includes this file): ASWebAuthenticationSession
// for signing in and LocalAuthentication for Face ID and Touch ID.
#import <AuthenticationServices/AuthenticationServices.h>
#import <LocalAuthentication/LocalAuthentication.h>
#include "ui_native.h"

@interface EskiuAuthAnchor : NSObject <ASWebAuthenticationPresentationContextProviding>
@end
@implementation EskiuAuthAnchor
- (ASPresentationAnchor)presentationAnchorForWebAuthenticationSession:(ASWebAuthenticationSession *)session {
#if TARGET_OS_OSX
    return NSApp.keyWindow ?: NSApp.mainWindow ?: NSApp.windows.firstObject;
#else
    return ui_view_controller().view.window;
#endif
}
@end

static ASWebAuthenticationSession *session;
static EskiuAuthAnchor *anchor;

static void tell(NSString *what) { ui_native_emit("auth", what.UTF8String); }

void auth_native_cancel(void) {
    ASWebAuthenticationSession *old = session;
    session = nil;
    [old cancel];
}

void auth_native_open(const char *address, const char *redirect, const char *state, int private_session) {
    auth_native_cancel();
    NSURL *url = [NSURL URLWithString:@(address)], *back = [NSURL URLWithString:@(redirect)];
    if (!url || !back.scheme) { tell(@"error invalid URL"); return; }
    __block __weak ASWebAuthenticationSession *mine;
    void (^done)(NSURL *, NSError *) = ^(NSURL *link, NSError *error) {
        dispatch_async(dispatch_get_main_queue(), ^{
            // One the app cancelled, or replaced, says nothing.
            if (!session || session != mine) return;
            session = nil;
            if (link) tell([@"link " stringByAppendingString:link.absoluteString]);
            else if (error.code == ASWebAuthenticationSessionErrorCodeCanceledLogin && [error.domain isEqualToString:ASWebAuthenticationSessionErrorDomain]) tell(@"cancelled");
            else tell([@"error " stringByAppendingString:error.localizedDescription ?: @"no answer"]);
        });
    };
    ASWebAuthenticationSession *next = nil;
    if ([back.scheme isEqualToString:@"https"]) {
        // An associated domain of the app, from iOS 17.4 and macOS 14.4.
        if (@available(iOS 17.4, macOS 14.4, *)) {
            next = [[ASWebAuthenticationSession alloc] initWithURL:url
                callback:[ASWebAuthenticationSessionCallback callbackWithHTTPSHost:back.host path:back.path.length ? back.path : @"/"]
                completionHandler:done];
        } else { tell(@"error an https redirect needs a newer system"); return; }
    } else next = [[ASWebAuthenticationSession alloc] initWithURL:url callbackURLScheme:back.scheme completionHandler:done];
    mine = next;
    session = next;
    if (!anchor) anchor = [EskiuAuthAnchor new];
    next.presentationContextProvider = anchor;
    next.prefersEphemeralWebBrowserSession = private_session != 0;
    if (![next start]) { session = nil; tell(@"error the browser could not be opened"); }
}

int biometric_native_kind(void) {
    LAContext *context = [LAContext new];
    if (![context canEvaluatePolicy:LAPolicyDeviceOwnerAuthenticationWithBiometrics error:nil]) return 0;
    switch (context.biometryType) {
        case LABiometryTypeTouchID: return 1;
        case LABiometryTypeFaceID: return 2;
        default: return 3;
    }
}

void biometric_native_check(const char *reason, int allow_passcode) {
    LAContext *context = [LAContext new];
    // With no passcode allowed, no button that promises one.
    if (!allow_passcode) context.localizedFallbackTitle = @"";
    [context evaluatePolicy:allow_passcode ? LAPolicyDeviceOwnerAuthentication : LAPolicyDeviceOwnerAuthenticationWithBiometrics
            localizedReason:@(reason) reply:^(BOOL ok, NSError *error) {
        const char *word = "failed";
        if (ok) word = "ok";
        else switch (error.code) {
            case LAErrorUserCancel: case LAErrorSystemCancel: case LAErrorAppCancel: case LAErrorUserFallback: word = "cancelled"; break;
            case LAErrorBiometryLockout: word = "locked"; break;
            case LAErrorBiometryNotAvailable: case LAErrorBiometryNotEnrolled: case LAErrorPasscodeNotSet: word = "unavailable"; break;
        }
        ui_native_emit("biometric", word);
    }];
}
