# watchy-app

The Watchy Flutter app. Part of [Watchy](https://github.com/htv-watchy/watchy).

The Flutter project is in [mac/](mac/README.md) (package `watchy_mac`): every screen, the
player, sign-in and the updater, for desktop and phones alike, plus the macOS, Windows and
Linux runners and installers.

The phone and tablet app lives in **[watchy-mobile](https://github.com/htv-watchy/watchy-mobile)**:
the Android and iOS runners, phone signing, the APK / Ad Hoc IPA / Play AAB builds and the phone
release. It uses `mac/` as a Flutter package, so a change to a screen is made here and reaches
the phones with the next watchy-mobile release. Pull requests here also build the phone app
against the branch (job `phone-check`).

Releases:
- Desktop: Actions tab, then **Desktop apps**, then Run workflow (`.github/workflows/app.yml`).
  Installed desktop apps update themselves from this repo's latest release.
- Phones: from watchy-mobile. **Phone install page** (`.github/workflows/install-page.yml`) keeps
  https://htv-watchy.github.io/watchy-app/ on the newest phone build, and each desktop release
  carries a copy of the latest phone APK and IPA for phones on 2.6.0 or older, which still
  check this repo.

`mac/assets/public` is a symlink to `public/`, the shared team, provider and matchup art
(also in watchy-web and watchy-tv). `tests/fixtures/` holds the sample playlist and guide
used by `mac/test`.

## Design
- Figma: [Watchy App](https://www.figma.com/design/cKEbDDUneo5Bfn8WY3g7x2/Watchy-App)
- Shared palette and tokens: [Watchy](https://www.figma.com/design/p5OUFkxEnG3T8aSXC7Gpf9/Watchy)
