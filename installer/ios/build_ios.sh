#!/bin/bash
# Builds a signed .ipa of Keystone (standalone app + AUv3 extension) for iPhone / iPad.
#   TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh                 # development: your own devices
#   TEAM_ID=ABCDE12345 METHOD=app-store ./installer/ios/build_ios.sh # TestFlight / App Store
set -euo pipefail
: "${TEAM_ID:?Set TEAM_ID to your Apple Developer team ID (Xcode > Settings > Accounts)}"
METHOD="${METHOD:-development}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$ROOT/build-ios"
ARCHIVE="$BUILD/Keystone.xcarchive"
OUT="$ROOT/dist/ios"

cmake -S "$ROOT" -B "$BUILD" -G Xcode -DCMAKE_SYSTEM_NAME=iOS \
      -DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM="$TEAM_ID"
xcodebuild -project "$BUILD/Keystone.xcodeproj" -scheme Keystone_Standalone -configuration Release \
           -destination "generic/platform=iOS" -archivePath "$ARCHIVE" -allowProvisioningUpdates archive

PLIST="$BUILD/ExportOptions.plist"
sed -e "s/@TEAM_ID@/$TEAM_ID/" -e "s/@METHOD@/$METHOD/" "$ROOT/installer/ios/ExportOptions.plist" > "$PLIST"
xcodebuild -exportArchive -archivePath "$ARCHIVE" -exportOptionsPlist "$PLIST" -exportPath "$OUT" -allowProvisioningUpdates
echo "Created $(ls "$OUT"/*.ipa)"
