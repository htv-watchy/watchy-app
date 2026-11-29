# AGENTS.md: watchy-app facts for every agent

## Design
- Figma file: [Watchy App](https://www.figma.com/design/cKEbDDUneo5Bfn8WY3g7x2/Watchy-App)
- Shared Figma file (palette and shared tokens): [Watchy](https://www.figma.com/design/p5OUFkxEnG3T8aSXC7Gpf9/Watchy), in the main watchy repo
- Figma file key: `cKEbDDUneo5Bfn8WY3g7x2`; working page node: `<node-id>` (fill in once the working page exists)
- Palette source and theme: `../watchy/core/lib/ui.dart` (the Dart code moved to watchy `core/` on Nov 29)
- Theme file: `watchyTheme()`, `titleFont`/`bodyFont` and `WatchyType` in `../watchy/core/lib/ui.dart`; icons `Ph.<concept>` in `../watchy/core/lib/icons.dart`
- Code Connect targets: widgets in watchy `core/lib/ui.dart` and private row widgets in `home.dart` / `guide.dart`
- Figma fields: research → ui-researcher · frames/prototype → canvas-designer · layout → ui-layout-engineer · type → type-designer · color → color-designer · a11y notes → a11y-designer · review notes → design-reviewer · Code Connect → app-bridge

## Integrations
- Auth contract: `../watchy/docs/pi-auth-service.md` (summary in `docs/app-map.md` → Data flow). Updates: GitHub releases/latest of `htv-watchy/watchy-app` (desktop) and `htv-watchy/watchy-mobile` (phones, `UPDATE_REPO` in its `defines.json`).
- Plans: `docs/integrations/<provider>-plan.md` (template `.claude/templates/integration-plan.md`; must be APPROVED before any integration work)

## Layers
Stack rules live in `.claude/LAYERS.md`; add overrides here in the same table format.

## QA
- Plan directory: `.qa/` (gitignored)
- Default test budget per slice: 12
- Base branch: `main`
- Levels, doubles and commands: `.claude/LAYERS.md` → QA

## Commands (run from `app/`; use `~/fvm/versions/stable/bin/flutter` if `flutter` is not on PATH)
Every build, run and test passes `--dart-define-from-file=defines.json`. App code and its tests are in `../watchy/core`.
- Analyze: `flutter analyze --no-fatal-infos`
- Format: `dart format <files>`
- Test: `flutter test --dart-define-from-file=defines.json` (bundle check only)
- Run: `flutter run -d macos --dart-define-from-file=defines.json [--dart-define=AUTH_URL=...]`
- Build: `flutter build macos|windows|linux --release --build-name=<v> --dart-define-from-file=defines.json --dart-define=APP_VERSION=<v>`; `./build_dmg.sh <v>`; `packaging/build_appimage.sh <v>`
- There is no codegen (no build_runner).

## Project conventions
- Map of files, patterns and platforms: `../watchy/core/docs/app-map.md`. Dart conventions live in watchy `AGENTS.md` → core/.
- Flat `app/lib/`; `StatefulWidget` + `setState`; `Api` passed by constructor; `Navigator.push` only for the player.
- Keyboard focus nav via `Pressable` (FocusableActionDetector); player keys via `Focus.onKeyEvent`.
- Terse style: type roles via `context.type` (no inline font sizes), Dart 3 records/patterns, imports `package:watchy_core/` from the shell.

## Hard rules
- Never build a stream key into the app; never log the secret (`channelKey()`, `<url>`).
- Updater release asset names (`-setup.exe`, `.dmg`, `-x86_64.AppImage`) stay stable.
- Fonts and art go through `assetPrefix` (`lib/bundle.dart`): never write a bare `'assets/...'` path or font family, or the phone app (watchy-mobile, where this is a package) loses it.
- Android/iOS runner changes (`AndroidManifest.xml`, `Info.plist`, entitlements, `MainActivity`) belong in `../watchy-mobile`: list them as a FOLLOW-UP.
- Mobile-unsafe code (`dart:io` Process, `exit`, hover-only affordances) is gated by platform.
- Never commit signing material (`.p12`, `.p8`, keystores, provisioning profiles, `key.properties`).
- No new dependencies without the user's approval. Never edit sibling repos (`../watchy*`).

## Git
- Commits: agents   (agents = subagents commit their own files, no push · user = nobody but the user commits)
- Format: Conventional Commits `<type>(<scope>): <summary>`; subagent trailer `Co-Authored-By: Claude <agent-name> <noreply@anthropic.com>`
- Branches: `<type>/<task-id>-<slug>`, created by the main agent only
- Scopes: `app`, `player`, `guide`, `home`, `updater`, `macos`, `windows`, `linux`, `mobile`, `ci`, `deps`

## Behavior rules format
| ID | Rule | Edge cases | Status |
| --- | --- | --- | --- |
