#!/bin/bash
# Builds dist/Keystone-<version>-macOS.pkg from a Release build.
#   cmake -B build -G Xcode && cmake --build build --config Release
#   ./installer/macos/make_installer.sh
#
# Optional signing + notarization (paid Apple Developer account):
#   export APP_CERT="Developer ID Application: Your Name (TEAMID)"
#   export INST_CERT="Developer ID Installer: Your Name (TEAMID)"
#   export NOTARY_PROFILE="keystone-notary"   # from: xcrun notarytool store-credentials keystone-notary
#
# Written for the bash 3.2 that ships with macOS: no arrays at all (under `set -u`, bash 3.2 treats an
# empty "${ARRAY[@]}" as an unbound variable and stops), every optional variable read as ${VAR:-},
# and no GNU-only options (sed -i is avoided).
set -eu

VERSION="${VERSION:-1.0.0}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="${BUILD_DIR:-$ROOT/build}/Keystone_artefacts/Release"
OUT="$ROOT/dist"
ID="com.humblebexaraudio.keystone"
APP_CERT="${APP_CERT:-}"
INST_CERT="${INST_CERT:-}"
NOTARY_PROFILE="${NOTARY_PROFILE:-}"

AU="$BUILD/AU/Keystone.component"
VST3="$BUILD/VST3/Keystone.vst3"
APP="$BUILD/Standalone/Keystone.app"
GUIDE="$ROOT/docs/Keystone User Guide.pdf"

for f in "$AU" "$VST3" "$GUIDE"; do
  if [ ! -e "$f" ]; then
    echo "Missing: $f"
    echo "Build Release first (cmake --build build --config Release), and the guide with python3 docs/make_user_guide.py."
    exit 1
  fi
done

WORK="$(mktemp -d "${TMPDIR:-/tmp}/keystone-pkg.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT

sign_bundle() {
  # $1 = bundle path. Signs only when APP_CERT is set.
  if [ -n "$APP_CERT" ]; then
    codesign --force --deep --timestamp --options runtime --sign "$APP_CERT" "$1"
  fi
}

mkdir -p "$WORK/au" "$WORK/vst3" "$WORK/app" "$WORK/guide" "$WORK/pkgs" "$OUT"
cp -R "$AU" "$WORK/au/";     sign_bundle "$WORK/au/Keystone.component"
cp -R "$VST3" "$WORK/vst3/"; sign_bundle "$WORK/vst3/Keystone.vst3"
cp "$GUIDE" "$WORK/guide/"
HAS_APP=0
if [ -d "$APP" ]; then
  cp -R "$APP" "$WORK/app/"; sign_bundle "$WORK/app/Keystone.app"; HAS_APP=1
fi

pkgbuild --root "$WORK/au"    --identifier "$ID.au"    --version "$VERSION" --install-location "/Library/Audio/Plug-Ins/Components" "$WORK/pkgs/Keystone-AU.pkg"
pkgbuild --root "$WORK/vst3"  --identifier "$ID.vst3"  --version "$VERSION" --install-location "/Library/Audio/Plug-Ins/VST3"       "$WORK/pkgs/Keystone-VST3.pkg"
pkgbuild --root "$WORK/guide" --identifier "$ID.guide" --version "$VERSION" --install-location "/Applications/Humble Bexar Audio"   "$WORK/pkgs/Keystone-Guide.pkg"
if [ "$HAS_APP" = 1 ]; then
  pkgbuild --root "$WORK/app" --identifier "$ID.app"   --version "$VERSION" --install-location "/Applications/Humble Bexar Audio"   "$WORK/pkgs/Keystone-App.pkg"
fi

# Fill in the version; drop the standalone-app lines (marked <!--APP-->) if it wasn't built.
DIST="$WORK/distribution.xml"
if [ "$HAS_APP" = 1 ]; then
  sed "s/@VERSION@/$VERSION/g" "$ROOT/installer/macos/distribution.xml" > "$DIST"
else
  sed -e "s/@VERSION@/$VERSION/g" -e '/<!--APP-->/d' "$ROOT/installer/macos/distribution.xml" > "$DIST"
fi

FINAL="$OUT/Keystone-$VERSION-macOS.pkg"
UNSIGNED="$WORK/Keystone-unsigned.pkg"
rm -f "$FINAL"
productbuild --distribution "$DIST" --package-path "$WORK/pkgs" --resources "$ROOT/installer/macos/resources" "$UNSIGNED"

if [ -n "$INST_CERT" ]; then
  productsign --sign "$INST_CERT" "$UNSIGNED" "$FINAL"
  if [ -n "$NOTARY_PROFILE" ]; then
    xcrun notarytool submit "$FINAL" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$FINAL"
  fi
else
  cp "$UNSIGNED" "$FINAL"
  echo "Note: unsigned installer. On other Macs: Control-click > Open, or System Settings > Privacy & Security > Open Anyway."
fi
echo "Created $FINAL"
