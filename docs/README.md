# auth documentation

Guides and reference for auth. The [README](../README.md) has the overview.

<!-- pages -->
- [API reference](api.md): every public function and type
<!-- /pages -->

## The way back

After signing in, the browser goes to the app's redirect. Register these with the provider, as
a public (or "native") client:

| Platform | Redirect | In the app |
|---|---|---|
| iOS, macOS | `com.example.tasks://auth` | `redirect` |
| Android | the same | `redirect`, and its scheme in `ui.toml`: `[app] scheme = "com.example.tasks"` |
| Linux, Windows | `http://127.0.0.1/`, any port | nothing, or `port` when the provider wants a fixed one |
| Web | the page's address, `https://example.com/tasks/` | nothing, or `web_redirect` with another page of the app |

- The scheme is the app's id backwards or alike: another app could register a short one.
- iOS 17.4 and macOS 14.4 also take an `https://` redirect of an associated domain.
- On Android the link comes through ui's `use_link_handler`, so the `Navigator` does not see it.
- On the web the token request comes from the page, and the provider must allow its origin
  (CORS). When it does not, leave `token_url` out and exchange the code on a server.

## Signing in

Call `sign_in()` from a press: a browser blocks a window that opens by itself, and iOS needs the
app's window on screen. The block with `use_auth` stays mounted until the result. Android can
close an app that waits behind the browser when memory is low: the sign-in is then lost, and the
person starts again.

`private_session` keeps iOS and macOS from sharing the browser's cookies, and from asking
whether the app may use the site. Linux and Windows cannot tell that the browser was closed:
show a button that calls `cancel()` while `busy`. They give up after 10 minutes.

## The result

`error` is null when `ok`. `"cancelled"` is the person's choice, not a failure to show. The
strings are borrowed: copy them, or keep them with
[securestore](https://github.com/eskiu-packages/ui-securestore).

```eskiu
string saved = secure_get("refresh");
if (saved != null) { auth.refresh(saved); }
```

An answer to `refresh` that brings a `refresh_token` replaces the old one. `"invalid_grant"`
means signing in again.

`id_token` is not verified here. It came straight from the provider over TLS, which is enough to
read who signed in; a server that gets it from the app must check its signature.

A provider that gives out a `client_secret` for apps (Google does for the desktop) takes it in
`client_secret`. It is no secret: anyone can read it in the app.

An app on the App Store that offers other companies' accounts has to offer an equivalent that
protects the person's data too, such as Sign in with Apple. This package has no native button for
it.

## Biometrics

```eskiu
use_biometrics(void(int status) { if (status == BiometricOk) { open_notes(); } });
if (biometric_kind() != BiometricNone) {
    Button("Open", void() { biometric_check("Open your notes", true); });
}
```

| Platform | What it asks |
|---|---|
| iOS, macOS | Face ID or Touch ID, or the device's code with `allow_passcode` |
| Android | BiometricPrompt, from Android 9; with `allow_passcode`, the PIN from Android 10 |
| Windows | Windows Hello, which always takes its PIN |
| Linux, web | nothing: `BiometricUnavailable` |

The answer is only for the app itself. It does not encrypt anything, and somebody who changes
the app can skip it.

`NSFaceIDUsageDescription` is what iOS shows the first time. Say yours in the app's `ui.toml`:

```toml
[ios.plist]
NSFaceIDUsageDescription = "Opens your notes"
```
