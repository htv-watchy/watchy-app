# Watchy desktop (Flutter): runners and installers

This is the desktop app shell, package `watchy_desktop`. The app itself (Home, Guide, the player,
sign-in, the self-updater) is `watchy_core` from [watchy `core/`](https://github.com/htv-watchy/watchy/tree/main/core),
a git dependency pinned by `pubspec.lock`; `lib/main.dart` only calls its `main()`. Screen and logic
changes go there. Installs from the DMG, the Windows installer, the AppImage and the
.deb/.rpm/pacman packages update themselves from this repo's latest GitHub release.

## Build

Releases are built by GitHub Actions (`.github/workflows/app.yml`): universal DMG (Apple
Silicon + Intel), Windows x64 installer + portable zip, Linux .deb (Ubuntu/Debian), .rpm
(Fedora), .pkg.tar.zst (Arch), AppImage + tar.gz. Locally, on each platform:

```bash
flutter build macos   --release --dart-define-from-file=defines.json --dart-define=APP_VERSION=2.0.0   # or: ./build_dmg.sh 2.0.0
flutter build windows --release --dart-define-from-file=defines.json --dart-define=APP_VERSION=2.0.0   # installer: packaging/installer.iss
flutter build linux   --release --dart-define-from-file=defines.json --dart-define=APP_VERSION=2.0.0   # AppImage: packaging/build_appimage.sh 2.0.0, then packaging/build_linux_packages.sh 2.0.0
```

The DMG is Developer ID-signed and notarized when the `MACOS_*` / `APPLE_*` secrets are
set (see `build_dmg.sh` and `.github/workflows/app.yml`); otherwise it's ad-hoc signed.

Linux needs `clang cmake ninja-build pkg-config libgtk-3-dev libmpv-dev`. Builds without
`APP_VERSION` never offer updates. `--dart-define=AUTH_URL=` overrides the sign-in endpoint.

Every build and run needs `--dart-define-from-file=defines.json`, or fonts and art are missing
(fonts and art come from `watchy_core`, under `packages/watchy_core/`).

## Tests

`flutter test --dart-define-from-file=defines.json` checks that the fonts and art resolve from
`watchy_core`. The app's own tests and screenshots are in watchy `core/test`.
