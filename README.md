# Watchy for Mac, Windows and Linux

Watch live NHL games on your computer. Pick a game, choose a broadcast, or browse what's on in a
TV-style guide, in dark or light. Part of [Watchy](https://github.com/htv-watchy) · Docs:
**[htv.zuxi.me](https://htv.zuxi.me)**

<p align="center">
  <img src="app/test/goldens/home.png" alt="Watchy on a computer: Home with a live game and its broadcasts" width="720">
</p>
<p align="center">
  <img src="app/test/goldens/guide.png" alt="The TV-style guide" width="360">
  <img src="app/test/goldens/home_light.png" alt="Home in the light theme" width="360">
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

The Flutter project is in [app/](app/README.md) (package `watchy_mac`): every screen, the
player, sign-in and the updater, for desktop and phones alike, plus the macOS, Windows and
Linux runners and installers.

The phone and tablet app lives in **[watchy-mobile](https://github.com/htv-watchy/watchy-mobile)**:
the Android and iOS runners, phone signing, the APK / Ad Hoc IPA / Play AAB builds and the phone
release. It uses `app/` as a Flutter package, so a change to a screen is made here and reaches
the phones with the next watchy-mobile release. Pull requests here also build the phone app
against the branch (job `phone-check`).

Releases:
- Desktop: Actions tab, then **Desktop apps**, then Run workflow (`.github/workflows/app.yml`).
  Installed desktop apps update themselves from this repo's latest release.
- Phones: from watchy-mobile. **Phone install page** (`.github/workflows/install-page.yml`) keeps
  https://htv-watchy.github.io/watchy-app/ on the newest phone build, and each desktop release
  carries a copy of the latest phone APK and IPA for phones on 2.6.0 or older, which still
  check this repo.

`app/assets/public` is a symlink to `public/`, the shared team, provider and matchup art
(also in watchy-web and watchy-tv). `tests/fixtures/` holds the sample playlist and guide
used by `app/test`.

## Design
- Figma: [Watchy App](https://www.figma.com/design/cKEbDDUneo5Bfn8WY3g7x2/Watchy-App)
- Shared palette and tokens: [Watchy](https://www.figma.com/design/p5OUFkxEnG3T8aSXC7Gpf9/Watchy)
