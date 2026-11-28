# Phase B: desktop packages per platform
Goal: every desktop release ships a native package for Mac Apple Silicon, Windows 11, Ubuntu, Fedora and Arch, and each install finds its own update.   Status: active

Decisions (Marcus, 2026-11-28, via the coordinator): targets are Mac Apple Silicon, Windows 11 x64, Ubuntu, Arch, Fedora. Keep the AppImage as the universal Linux fallback. Existing asset names (`-macos.dmg`, `-windows-x64-setup.exe`, `-linux-x86_64.AppImage`) are a release contract and do not change.

Formats picked:
- Mac: the existing DMG, a universal binary (native arm64 + x86_64); CI fails if arm64 is missing. Developer ID signing and notarization stay on the existing secrets.
- Windows 11: the existing x64 Inno Setup installer and portable zip.
- Ubuntu: `Watchy-<v>-linux-amd64.deb`. Fedora: `Watchy-<v>-linux-x86_64.rpm`. Arch: `Watchy-<v>-linux-x86_64.pkg.tar.zst` (install with `pacman -U`). All three built by nfpm from the AppImage's AppDir, so libmpv and friends are bundled under `/opt/watchy` and one build works across distro versions (Ubuntu ships libmpv.so.1 on 22.04 but .so.2 later; Fedora and Arch ship .so.2).
- Package installs update through the system package tool behind `pkexec` (the wrapper sets `WATCHY_PACKAGE=deb|rpm|pacman`).

## B1 · Native Linux packages, checked per-distro, updater aware
Status: in-progress   Depends: —   Session: cloud-1
Accept: a manual release attaches the .deb, .rpm and .pkg.tar.zst next to the AppImage; CI installs each package in Ubuntu 22.04/24.04, Fedora and Arch containers and finds no missing library; the macOS job proves arm64 is in the binary; existing asset names unchanged; updater picks `-linux-amd64.deb` / `-linux-x86_64.rpm` / `-linux-x86_64.pkg.tar.zst` for package installs and installs them via pkexec; `flutter analyze` and `flutter test` pass.
| ID | Agent | Files | Status |
| B1.1 | platform-engineer | `mac/packaging/build_linux_packages.sh`, `mac/packaging/nfpm.yaml`, `mac/packaging/watchy-wrapper.sh`, `.github/workflows/app.yml` | todo |
| B1.2 | logic-builder | `mac/lib/updater.dart` | todo |
| B1.3 | test-writer | `mac/test/updater_test.dart` | todo |
