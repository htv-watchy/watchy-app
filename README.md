# watchy-app

The Watchy Flutter app: macOS, Windows and Linux today, mobile next. Part of
[Watchy](https://github.com/htv-watchy/watchy).

The Flutter project is in [mac/](mac/README.md).

Releases: Actions tab, then **Desktop apps**, then Run workflow (`.github/workflows/app.yml`).
Installed apps update themselves from this repo's latest release.

`mac/assets/public` is a symlink to `public/`, the shared team, provider and matchup art
(also in watchy-web and watchy-tv). `tests/fixtures/` holds the sample playlist and guide
used by `mac/test`.

## Design
- Figma: [Watchy App](https://www.figma.com/design/cKEbDDUneo5Bfn8WY3g7x2/Watchy-App)
- Shared palette and tokens: [Watchy](https://www.figma.com/design/p5OUFkxEnG3T8aSXC7Gpf9/Watchy)
