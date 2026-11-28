#!/usr/bin/env bash
# Builds the native Linux packages from the AppImage's AppDir (run packaging/build_appimage.sh first):
#   dist/Watchy-<v>-linux-amd64.deb          Ubuntu, Debian, Mint, Pop!_OS   (sudo apt install ./…)
#   dist/Watchy-<v>-linux-x86_64.rpm         Fedora, openSUSE                (sudo dnf install ./…)
#   dist/Watchy-<v>-linux-x86_64.pkg.tar.zst Arch, Manjaro, EndeavourOS      (sudo pacman -U …)
# These names are a release contract with lib/updater.dart. Needs nfpm on PATH:
#   go install github.com/goreleaser/nfpm/v2/cmd/nfpm@v2.49.0
#   packaging/build_linux_packages.sh <version>
set -euo pipefail
cd "$(dirname "$0")/.."
VERSION=${1:-0.0.0}
OUT=dist
[ -x build/AppDir/usr/bin/watchy ] || { echo "build/AppDir is missing: run packaging/build_appimage.sh first"; exit 1; }
command -v nfpm >/dev/null || { echo "nfpm not found: go install github.com/goreleaser/nfpm/v2/cmd/nfpm@v2.49.0"; exit 1; }
mkdir -p "$OUT" build/AppDir/usr/lib build/pkg

for kind in deb rpm pacman; do
  cat > "build/pkg/watchy-$kind" <<RUN
#!/bin/sh
# Watchy launcher ($kind package). Flutter finds data/ and lib/ next to the binary.
export LD_LIBRARY_PATH="/opt/watchy/deps:/opt/watchy/lib\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}"
export WATCHY_PACKAGE=$kind
exec /opt/watchy/watchy "\$@"
RUN
  chmod 755 "build/pkg/watchy-$kind"
done

export WATCHY_VERSION="$VERSION"
nfpm package --config packaging/nfpm.yaml --packager deb --target "$OUT/Watchy-$VERSION-linux-amd64.deb"
nfpm package --config packaging/nfpm.yaml --packager rpm --target "$OUT/Watchy-$VERSION-linux-x86_64.rpm"
nfpm package --config packaging/nfpm.yaml --packager archlinux --target "$OUT/Watchy-$VERSION-linux-x86_64.pkg.tar.zst"
ls -la "$OUT"
