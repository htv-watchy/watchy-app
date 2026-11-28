#!/usr/bin/env bash
# Wraps the Flutter Linux bundle into an AppImage (plus a .tar.gz), bundling libmpv and
# its dependencies. Build on the oldest distro you want to support (CI uses Ubuntu 22.04).
#   packaging/build_appimage.sh <version>
set -euo pipefail
cd "$(dirname "$0")/.."
VERSION=${1:-0.0.0}
BUNDLE=build/linux/x64/release/bundle
OUT=dist
TOOLS=build/appimage-tools
mkdir -p "$OUT" "$TOOLS"

fetch() { [ -x "$TOOLS/$1" ] || { curl -fsSL -o "$TOOLS/$1" "$2"; chmod +x "$TOOLS/$1"; }; }
fetch linuxdeploy https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
fetch appimagetool https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
export APPIMAGE_EXTRACT_AND_RUN=1 NO_STRIP=1

APPDIR=build/AppDir
ICONS=packaging/icons   # Watchy logo, from packaging/make_icons.py
APP_ID=me.watchy.watchy
rm -rf "$APPDIR" && mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/share/applications" "$APPDIR/usr/share/metainfo"
cp -R "$BUNDLE"/. "$APPDIR/usr/bin/"
cp "packaging/$APP_ID.desktop" "$APPDIR/usr/share/applications/$APP_ID.desktop"
cp "packaging/$APP_ID.metainfo.xml" "$APPDIR/usr/share/metainfo/$APP_ID.metainfo.xml"
# Every hicolor size the docks, launchers and task switchers ask for (HiDPI uses the larger ones).
for size in 16 24 32 48 64 128 256 512; do
  mkdir -p "$APPDIR/usr/share/icons/hicolor/${size}x${size}/apps"
  cp "$ICONS/$size.png" "$APPDIR/usr/share/icons/hicolor/${size}x${size}/apps/$APP_ID.png"
done
mkdir -p "$APPDIR/usr/share/icons/hicolor/scalable/apps"
cp packaging/app-icon.svg "$APPDIR/usr/share/icons/hicolor/scalable/apps/$APP_ID.svg"

# Copy shared-library dependencies of the app and its plugins (libmpv, ffmpeg, ...)
# into usr/lib; core system libs (glibc, GL, X11/Wayland) stay on the host per the
# AppImage exclude list, which is what keeps it portable across distros.
"$TOOLS/linuxdeploy" --appdir "$APPDIR" \
  --executable "$APPDIR/usr/bin/watchy" \
  $(for so in "$APPDIR"/usr/bin/lib/*.so; do echo --deploy-deps-only "$so"; done) \
  --desktop-file "$APPDIR/usr/share/applications/$APP_ID.desktop" \
  --icon-file "$APPDIR/usr/share/icons/hicolor/256x256/apps/$APP_ID.png"

# Flutter looks for data/ and lib/ next to the executable, so launch it from usr/bin.
cat > "$APPDIR/AppRun" <<'RUN'
#!/bin/sh
HERE="$(dirname "$(readlink -f "$0")")"
export LD_LIBRARY_PATH="$HERE/usr/lib:$HERE/usr/bin/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$HERE/usr/bin/watchy" "$@"
RUN
chmod +x "$APPDIR/AppRun"

ARCH=x86_64 "$TOOLS/appimagetool" --no-appstream "$APPDIR" "$OUT/Watchy-$VERSION-linux-x86_64.AppImage"
tar -C "$BUNDLE/.." -czf "$OUT/Watchy-$VERSION-linux-x86_64.tar.gz" --transform "s,^bundle,watchy-$VERSION," bundle
ls -la "$OUT"
