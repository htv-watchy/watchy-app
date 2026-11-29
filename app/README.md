# Watchy (Flutter): the shared app, desktop runners

The phone and tablet app (Android, iOS) is built from this package by
[watchy-mobile](https://github.com/htv-watchy/watchy-mobile), which holds the phone runners and
releases. Fonts and art are looked up through `lib/bundle.dart`, so they resolve both here and
when this package is a dependency.

Desktop version of the Watchy TV apps: **Home** (one row per live game, click a stream to
play) and **Guide** (TV-guide grid). Users sign in with a Watchy account at the stream
server's `/auth/key` endpoint, which returns the stream key; nothing secret is built in.
Video plays through `media_kit` (libmpv) on all three platforms. Installs from the
DMG, the Windows installer, the AppImage and the .deb/.rpm/pacman packages update themselves
from the latest GitHub release (`lib/updater.dart`; packages ask for the admin password via pkexec).

Stream format (gear icon → Playback): Auto (default) / fMP4 / MPEG-TS. Auto starts with
fMP4, since libmpv plays it on all three platforms, and falls back to MPEG-TS once if a
channel won't start (`lib/streams.dart`).

Player keys: ↑/↓ change stream, Space pause, Enter retry, Esc back. Clicking a stream chip
at the bottom switches between feeds of the same game.

## Build

Releases are built by GitHub Actions (`.github/workflows/app.yml`): universal DMG (Apple
Silicon + Intel), Windows x64 installer + portable zip, Linux .deb (Ubuntu/Debian), .rpm
(Fedora), .pkg.tar.zst (Arch), AppImage + tar.gz. Locally, on each platform:

```bash
flutter build macos   --release --dart-define=APP_VERSION=2.0.0   # or: ./build_dmg.sh 2.0.0
flutter build windows --release --dart-define=APP_VERSION=2.0.0   # installer: packaging/installer.iss
flutter build linux   --release --dart-define=APP_VERSION=2.0.0   # AppImage: packaging/build_appimage.sh 2.0.0, then packaging/build_linux_packages.sh 2.0.0
```

The DMG is Developer ID-signed and notarized when the `MACOS_*` / `APPLE_*` secrets are
set (see `build_dmg.sh` and `.github/workflows/app.yml`); otherwise it's ad-hoc signed.

Linux needs `clang cmake ninja-build pkg-config libgtk-3-dev libmpv-dev`. Builds without
`APP_VERSION` never offer updates. `--dart-define=AUTH_URL=` overrides the sign-in endpoint.

`assets/public` is a symlink to the website's `public/` folder (logos and matchup art).

## Tests / screenshots (any OS)

```bash
flutter test                                   # parser checks
flutter test --update-goldens test/screens_test.dart   # re-render test/goldens/*.png
```
