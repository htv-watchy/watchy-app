# Phase A: phone and tablet (iOS and Android)

> Nov 29: the Android/iOS runners, phone signing and phone releases moved to htv-watchy/watchy-mobile. Dart work for phones still lands here (app/lib); runner, signing and release work goes to watchy-mobile.
Goal: ship Watchy on iOS and Android with the approved Watchy App phone and tablet screens, without breaking the desktop builds.   Status: active

Design: Watchy App Figma `cKEbDDUneo5Bfn8WY3g7x2`, page "Screens - Mobile" (`1:3`). Fonts and icons follow `../watchy/docs/design/foundations/fonts-and-icons.md` (Barlow Condensed + PT Sans, Phosphor Regular), which wins over the fonts and icons drawn in the App file. Sign-in follows `../watchy/docs/pi-auth-service.md` (v2, key.zuxi.me).

Dependencies approved by Marcus (2026-11-28) for this phase: `phosphor_flutter`, `passkeys`, `flutter_secure_storage`, `flutter_web_auth_2`, `app_links`. Any other new package still needs his approval.

Phone frames (Dark / Light): Home `29:1290` / `29:1474` · Game sheet `30:1304` / `30:1401` · Guide `20:334` / `20:422` · Settings `20:466` / `20:513` · Sign in `21:436` / `21:473` · Sign in waiting for browser `37:140` · Player landscape `21:500` · Approve TV sign-in `38:1610`.
Tablet frames: Home `33:1635` · Game sheet `33:2004` · Guide `22:692` · Settings `33:2491` · Sign in `23:2070`. Splash page `34:124`.

## A1 · Add iOS and Android targets
Status: review   Depends: —   Session: cloud-1   Linear: POO-36
Accept: `app/ios` and `app/android` exist (bundle id `me.watchy.app`, display name "Watchy", iOS 15+, Android minSdk 24, INTERNET permission); updater is off on iOS and Android; Auto stream format picks fMP4 on iOS and Android; desktop runners and release assets unchanged; CI builds an Android debug APK and an unsigned iOS build on PRs; `flutter analyze` and `flutter test` pass.
| ID | Agent | Files | Status |
| A1.1 | platform-engineer | `app/ios/**`, `app/android/**`, `.github/workflows/app.yml`, `.gitignore` | done |
| A1.2 | logic-builder | `app/lib/updater.dart`, `app/lib/streams.dart`, `app/test/streams_test.dart` | done |

## A2 · Fonts, icons and type roles
Status: done   Depends: —   Session: cloud-1
Accept: Barlow Condensed SemiBold and PT Sans Regular/Bold bundled (OFL texts in `docs/fonts/`), DM Sans and IBM Plex removed; type roles (`display` … `code`) with Desktop and Phone size sets; every Material icon replaced by `phosphor_flutter` Regular per the concept table; desktop goldens re-rendered.
Note: phosphor_flutter 2.1.0 (latest) doesn't compile on Flutter 3.50 (`IconData` is now a final class), so the Phosphor Regular font is bundled and mapped in `app/lib/icons.dart` instead; no new dependency.

## A3 · Ice colours and light/dark/system theme
Status: done   Depends: A2   Session: cloud-1
Accept: palette from `../watchy/tokens/watchy.tokens.json` (Ice Dark and Light); theme follows Settings → Appearance (System, Light, Dark), persisted; brand strips stay dark in both.
Note: "brand strips" = matchup/hero artwork tiles; with the token rule "video UI is always Dark" (tokens.md §5) the player and anything drawn over video or artwork pin the Dark palette.
| ID | Agent | Files | Status |
| A3.1 | main agent | `app/lib/ui.dart`, `app/lib/main.dart`, `app/lib/settings.dart` | done |
| A3.2 | main agent | `app/lib/home.dart`, `app/lib/guide.dart`, `app/lib/setup.dart`, `app/lib/player.dart`, `app/lib/updater.dart` | done |
| A3.3 | main agent | `app/test/theme_test.dart`, `app/test/goldens/*` | done |

## A4 · Phone and tablet shell, Settings
Status: done   Depends: A3   Session: cloud-1   Linear: POO-43
Accept: width-based layout (phone < 600, tablet 600–1100, desktop above); bottom nav Home / Guide / Settings on phone and tablet; Settings screen per `20:466` and `33:2491` (Appearance, Playback, Account); desktop header unchanged.
Note: "Manage account" (in the Figma account row) waits for A8: opening the browser needs `url_launcher` or the A8 web-auth package. The account line reads "Signed in with a password" until A8 adds passkeys.
| ID | Agent | Files | Status |
| A4.1 | main agent | `app/lib/nav.dart`, `app/lib/main.dart`, `app/lib/settings.dart` | done |
| A4.2 | main agent | `app/test/shell_test.dart` | done |

## A5 · Phone and tablet Home and game sheet
Status: done   Depends: A4   Session: cloud-3   Linear: POO-44
Accept: hero carousel, Live now and Up next rails, a team rail, game sheet with broadcast list per `29:1290`, `30:1304`, `33:1635`, `33:2004`.
Decided (Marcus, 2026-11-28): the team rail uses a Favourite team picked in Settings → Home (pref `favouriteTeam`); the rail is hidden until one is set.
Note: touch widths get `TouchHome`; desktop keeps the list Home and its goldens. See all opens a sheet with the rail's full grid. Phone sheet is a bottom sheet; tablet is a centred 600-wide dialog.
| ID | Agent | Files | Status |
| A5.1 | main agent | `app/lib/home.dart`, `app/lib/game_sheet.dart`, `app/lib/assets.dart` | done |
| A5.2 | main agent | `app/lib/settings.dart`, `app/lib/main.dart` | done |
| A5.3 | main agent | `app/test/home_test.dart`, `app/test/shell_test.dart` | done |

## A6 · Phone and tablet Guide
Status: done   Depends: A4   Session: cloud-3   Linear: POO-45
Accept: guide per `20:334` and `22:692`: sticky channel column, sideways time scroll, now-line, tap to watch.
Note: the grid starts half an hour before now and runs to the last programme (3 to 12 hours); phone draws 86 px per half hour, tablet fits two hours in the width. Phone rows name the provider over the matchup, tablet rows the matchup over the provider. Tap plays; long-press shows the programme in the detail header. Desktop guide unchanged.
| ID | Agent | Files | Status |
| A6.1 | main agent | `app/lib/guide.dart` | done |
| A6.2 | main agent | `app/test/guide_touch_test.dart` | done |

## A7 · Phone player
Status: done   Depends: A4   Session: cloud-2   Linear: POO-46
Accept: landscape player per `21:500`: tap toggles controls, back, pause, ±10 s, live edge, broadcast chips; no hover-only controls on touch. Cast and PiP buttons only if Marcus approves the extra dependencies.
Note: the player is a pushed route, so it doesn't need the A4 shell. Touch layout on iOS/Android (phones lock landscape, tablets don't); desktop player unchanged. The top-right options button opens the Stream format sheet. Cast and PiP left out (no approved dependency); screen wake lock is a follow-up (needs a dependency).
| ID | Agent | Files | Status |
| A7.1 | main agent | `app/lib/player_controls.dart`, `app/lib/player.dart` | done |
| A7.2 | main agent | `app/test/player_controls_test.dart` | done |

## A8 · Sign-in v2 on every platform (POO-23)
Status: done   Depends: A3; watchy PR 9 deployed; Apple Team ID and Android release cert   Session: cloud-1   Linear: POO-23
Accept: Split sign-in per `21:436` / `23:2070` and the waiting screen `37:140`. On iOS and Android the passkey button uses native passkeys (Face ID / fingerprint) through `/api/passkey/native/*` (contract section "Native passkeys in the phone app", watchy PR 9), with the PKCE browser handoff as the fallback and on desktop; adding a passkey from the app uses `/api/passkey/native/register/*`. iOS needs the `webcredentials:key.zuxi.me` Associated Domains entitlement; Android needs its package and release cert in assetlinks. Password fallback signs in with `device`; device token in the OS secure store, no saved password; `refresh` on launch and on stream 401/403/404; sign out calls `/api/signout`.
Note: the passkeys plugin needs macOS 13.5 (Mac minimum raised from 12.0) and iOS 16 (iOS 15 falls back to the browser). Manage account (Settings, phone and desktop) opens key.zuxi.me/account. Deps added with Marcus's approval: passkeys, flutter_secure_storage, flutter_web_auth_2 (web view stubbed on Linux/Windows), crypto, url_launcher.

## A9 · Approve TV sign-in from the phone
Status: review   Depends: A8; Apple Team ID and Android release certificate   Session: cloud-1   Linear: POO-47
Accept: `https://key.zuxi.me/link` opens the app (Associated Domains, verified app link); approve screen per `38:1610`.

## A10 · Signed phone releases
Status: review   Depends: A1; signing material from Marcus   Session: cloud-1   Linear: POO-40
Accept: a manual release run builds a release-signed Android APK (plus an AAB artifact) and a signed iOS IPA (Ad Hoc, or Enterprise) from repository secrets (names only in the workflow, nothing printed); the release gets `Watchy-<v>-android.apk`, `Watchy-<v>-ios.ipa` and `manifest.plist`; GitHub Pages serves an install page with the `itms-services` link; missing secrets or a failed phone build never block the desktop release; PR builds stay debug/unsigned; desktop asset names unchanged. Scope changed from TestFlight to install from a link (Marcus, 2026-11-28). Phone app id changed from `me.watchy.app` to `tech.fenna.watchy` on iOS and Android to match the Ad Hoc profile (Marcus, 2026-11-28); key service: `APPLE_APP_IDS=<TEAMID>.tech.fenna.watchy`, `ANDROID_PACKAGE=tech.fenna.watchy`.
| ID | Agent | Files | Status |
| A10.1 | platform-engineer | `.github/workflows/app.yml`, `app/android/app/build.gradle.kts`, `app/ios/Flutter/Release.xcconfig`, `app/ios/.gitignore`, `app/packaging/ios_signing.sh`, `app/packaging/ios_ota.sh`, `docs/phone-signing.md` | done |

## A11 · Phone update check on launch
Status: review   Depends: A10   Session: cloud-4   Linear: POO-49
Accept: sideloaded Android and iOS builds check the latest release on every launch (desktop `isNewer` logic) and prompt once per launch when it is newer; the header update button stays. Android downloads `Watchy-<v>-android.apk` and opens the system installer (`REQUEST_INSTALL_PACKAGES`, FileProvider, `tech.fenna.watchy/update` channel), sending the user to "Install unknown apps" first if needed and retrying on resume. iOS opens `itms-services://` with the Pages `manifest.plist` (url_launcher). Off with `STORE_BUILD=true` (the AAB) and in dev builds (APP_VERSION 0.0.0). No new packages. Neither OS allows a silent install: the user confirms the system prompt.
| ID | Agent | Files | Status |
| A11.1 | main agent | `app/lib/updater.dart`, `app/lib/main.dart`, `app/android/app/src/main/AndroidManifest.xml`, `app/android/app/src/main/kotlin/tech/fenna/watchy/MainActivity.kt`, `app/android/app/src/main/res/xml/update_paths.xml`, `.github/workflows/app.yml` | done |
| A11.2 | main agent | `app/test/updater_test.dart` | done |

## A12 · Phone remote control screens
Status: review   Depends: POO-63 (PR 22); relay on key.zuxi.me; watchy-tv 2.1.0 receivers   Session: cloud-5   Linear: POO-64
Accept: per `../watchy/docs/remote-control.md` → Controller UI: "Watch on…" in the game sheet (per broadcast) and the touch player lists this account's TVs with On Wi-Fi / Via internet / Offline, picking one sends `open` and shows the remote screen; remote screen shows the TV's title and feed, playing or paused, play/pause, stop, volume slider and mute (hidden when `can_volume` is false), the path badge and Change broadcast for the same game; a mini bar on Home while the TV is on its player; `RemoteHub.networkChanged()` on app resume; the direct `auth` sends an optional `name`.
Note: iOS and Android only (desktop has no controller UI). One TV at a time; the mini bar shows for the TV picked in this app session (the app doesn't poll every TV at launch). No Figma frames exist for these screens: built from the Ice palette and the phone components (Broadcast row, type roles, Phosphor `screencast`, `television-simple`, `speaker-high`, `speaker-x`).
| ID | Agent | Files | Status |
| A12.1 | main agent | `app/lib/remote_control.dart`, `app/lib/remote_ui.dart`, `app/lib/remote.dart`, `app/lib/remote_link.dart`, `app/lib/icons.dart` | done |
| A12.2 | main agent | `app/lib/main.dart`, `app/lib/game_sheet.dart`, `app/lib/home.dart`, `app/lib/player.dart`, `app/lib/player_controls.dart` | done |
| A12.3 | main agent | `app/test/remote_ui_test.dart`, `app/test/remote_control_test.dart` | done |

## A13 · Point the app at watchy.zuxi.me
Status: review   Depends: watchy PR 14 (backend on both hosts); release waits for the Pi deploy (POO-71)   Session: cloud   Linear: POO-69
Accept: per `../watchy/docs/pi-auth-service.md` → Moving to watchy.zuxi.me: default `AUTH_ORIGIN` `https://watchy.zuxi.me` (sign-in, handoff, Manage account, relay, TV approval); `/link` links from both watchy.zuxi.me and key.zuxi.me open the approve screen; iOS `webcredentials`/`applinks` and Android `/link` intent filters for both hosts; native passkey sign-in asks for watchy.zuxi.me and retries with `{"legacy":true}` when the OS finds none; `passkey_upgrade` from the native verify offers a one-tap "Update your passkey".
| ID | Agent | Files | Status |
| A13.1 | main agent | `app/lib/auth.dart`, `app/lib/signin.dart`, `app/lib/setup.dart`, `app/lib/approve.dart`, `app/lib/settings.dart`, copy in `main.dart`/`remote_link.dart` | done |
| A13.2 | main agent | `app/ios/Runner/Runner.entitlements`, `app/android/app/src/main/AndroidManifest.xml`, `docs/phone-signing.md`, `.github/workflows/app.yml` | done |
| A13.3 | main agent | `app/test/auth_test.dart`, `app/test/approve_test.dart`, `app/test/remote_test.dart`, `app/test/signin_screens_test.dart` | done |
