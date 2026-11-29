# Watchy for Mac, Windows and Linux

Watch live NHL games on your computer. Pick a game, choose a broadcast, or browse what's on in a
TV-style guide, in dark or light. Part of [Watchy](https://github.com/htv-watchy) · Docs:
**[htv.zuxi.me](https://htv.zuxi.me)**

<p align="center">
  <img src="https://github.com/htv-watchy/watchy/raw/main/core/test/goldens/home.png" alt="Watchy on a computer: Home with a live game and its broadcasts" width="720">
</p>
<p align="center">
  <img src="https://github.com/htv-watchy/watchy/raw/main/core/test/goldens/guide.png" alt="The TV-style guide" width="360">
  <img src="https://github.com/htv-watchy/watchy/raw/main/core/test/goldens/home_light.png" alt="Home in the light theme" width="360">
</p>

## Download

Get the file for your computer from the **[latest release](https://github.com/htv-watchy/watchy-app/releases/latest)**,
or from the [download page](https://htv.zuxi.me/downloads/), which picks it for you:

| Computer | File |
|---|---|
| Mac | `Watchy-<version>-macos.dmg` |
| Windows (64-bit) | `Watchy-<version>-windows-x64-setup.exe`, or the portable `.zip` |
| Linux (x86-64) | `.AppImage`, or the `.deb`, `.rpm`, `.pkg.tar.zst` or `.tar.gz` package |

Install steps for each system are in [Install the apps](https://htv.zuxi.me/watch/install/). The
app updates itself after that. You sign in with a Watchy account; ask the person who gave you
Watchy for one. For phones and tablets, see [watchy-mobile](https://github.com/htv-watchy/watchy-mobile).

## How this repo is laid out

The Dart code (every screen, the player, sign-in and the updater) is the Flutter package
`watchy_core` in **[watchy `core/`](https://github.com/htv-watchy/watchy/tree/main/core)**, shared
with the phone app. A change to a screen or to app logic is a PR there; its CI builds this app and
the phone app against it. This repo is the desktop app around it:

| Path | What |
|---|---|
| `app/lib/main.dart` | Calls `watchy_core`'s `main()` |
| `app/pubspec.yaml` / `pubspec.lock` | `watchy_core` as a git dependency (htv-watchy/watchy `core/`, `ref: main`); the lock pins the commit |
| `app/defines.json` | Build defines: fonts and art under `packages/watchy_core/`. Every build passes `--dart-define-from-file=defines.json` |
| `app/macos`, `app/windows`, `app/linux` | The desktop runners |
| `app/packaging`, `app/build_dmg.sh` | Installers: DMG, Inno Setup, AppImage, deb/rpm/pacman |
| `.github/workflows/app.yml` | PR builds and the desktop release |
| `.github/workflows/install-page.yml` | Serves the phone install page |

The phone and tablet app lives in **[watchy-mobile](https://github.com/htv-watchy/watchy-mobile)**:
the Android and iOS runners, phone signing and the phone release.

Releases:
- Desktop: Actions tab, then **Desktop apps**, then Run workflow (`.github/workflows/app.yml`).
  It builds the newest watchy main (`core/`) by default and names the core commit in the notes.
  Installed desktop apps update themselves from this repo's latest release.
- Phones: from watchy-mobile. **Phone install page** (`.github/workflows/install-page.yml`) keeps
  https://htv-watchy.github.io/watchy-app/ on the newest phone build, and each desktop release
  carries a copy of the latest phone APK and IPA for phones on 2.6.0 or older, which still
  check this repo.

To work against a local watchy checkout, create `app/pubspec_overrides.yaml` (gitignored) with the
`flutter_web_auth_2_desktop_webview` override from `app/pubspec.yaml` plus:

```yaml
  watchy_core:
    path: ../../watchy/core
```

The layout before the move (Nov 29, 2026) is on the branch `pre-core-move`.

## Design
- Figma: [Watchy App](https://www.figma.com/design/cKEbDDUneo5Bfn8WY3g7x2/Watchy-App)
- Shared palette and tokens: [Watchy](https://www.figma.com/design/p5OUFkxEnG3T8aSXC7Gpf9/Watchy)
