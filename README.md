<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/eskiu-lang/eskiu/main/assets/logo-dark.svg">
    <img src="https://raw.githubusercontent.com/eskiu-lang/eskiu/main/assets/logo-light.svg" alt="Eskiu logo" width="72">
  </picture>
</p>

<h2 align="center">auth</h2>
<p align="center">Signing in and biometrics for Eskiu apps.</p>
<p align="center"><sub>Part of the <a href="https://github.com/eskiu-lang">Eskiu</a> project</sub></p>
<p align="center">
  <a href="https://eskiu-lang.org">eskiu-lang.org</a> &nbsp;&middot;&nbsp;
  <a href="docs/README.md">Guide</a> &nbsp;&middot;&nbsp;
  <a href="docs/api.md">API</a> &nbsp;&middot;&nbsp;
  <a href="examples/">Examples</a> &nbsp;&middot;&nbsp;
  <a href="https://github.com/eskiu-lang/eskiu">The language</a>
</p>

<p align="center">
  <a href="https://github.com/eskiu-packages/ui-auth/actions/workflows/ci.yml?query=branch%3Adevelop"><img src="https://github.com/eskiu-packages/ui-auth/actions/workflows/ci.yml/badge.svg?branch=develop" alt="CI"></a>
  <img src="https://img.shields.io/badge/version-0.1.0-6448d4" alt="Version 0.1.0">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue" alt="License: MIT"></a>
</p>

---

`auth` signs people in to an [ui](https://github.com/eskiu-packages/ui) app with any provider of
OAuth 2.0 or OpenID Connect, and asks for a fingerprint or a face.

- **The system's browser.** The password is typed there, with the sessions and password manager
  the person already has. The app never sees it.
- **PKCE and state** on every sign-in, with values from the system's secure generator.
- **The way back on each platform.** The app's scheme on iOS, Android and macOS, a server on
  127.0.0.1 on Linux and Windows, and the page's own address on the web.
- **Tokens, or only the code** when a server of yours exchanges it. `refresh` asks for new ones
  with no browser.
- **Biometrics.** Face ID, Touch ID, Android's BiometricPrompt and Windows Hello, with the
  device's code as a second choice.

## Signing in

```eskiu
import <ui>;
import <auth>;
import <securestore>;

void SignIn() {
    *Auth auth = use_auth(AuthConfig{
        authorize_url: "https://id.example.com/authorize",
        token_url: "https://id.example.com/token",
        client_id: "tasks",
        scope: "openid email",
        redirect: "com.example.tasks://auth",
    }, void(AuthResult r) {
        if (r.ok && r.refresh_token != null) { secure_set("refresh", r.refresh_token); }
    });
    Button(auth.busy ? "Waiting" : "Sign in", void() { auth.sign_in(); });
}
```

[examples/signin](examples/signin) is a whole app.

## Documentation

- [Setting up the redirects](docs/README.md#the-way-back)
- [The result, and refreshing](docs/README.md#the-result)
- [Biometrics](docs/README.md#biometrics)
- [API reference](docs/api.md): every public function and type

## Install

In an app made with ui 0.10 (Eskiu 0.19 or newer):

```bash
eskiuc add auth --git https://github.com/eskiu-packages/ui-auth --rev v0.1.0
```

## License

MIT. See [LICENSE](LICENSE).
