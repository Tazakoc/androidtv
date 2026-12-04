#!/bin/bash
# Builds the Fix app (app.stremioorigin.tv.fix, the debug build) as a release of this fork, the APK its Update button
# installs (MainActivity points it at Tazakoc/androidtv's releases). Run in WSL from a clean checkout, then publish:
#   tools/androidtv/fork-release.sh 1.2.1 0     -> dist/stremio-origin-androidtv-1.2.10.apk
#   gh release create v1.2.10 dist/stremio-origin-androidtv-1.2.10.apk -R Tazakoc/androidtv --title ... --notes ...
# The version: the upstream x.y.z with the fork's own build as a last digit (1.2.1 -> 1.2.10, 1.2.11 ...; 1.2.2 -> 1.2.20),
# so a fork build always sorts above its upstream and below the next. Ceiling: an upstream patch number of 10 or more
# no longer fits under the versionCode (x*10000 + y*100 + z); the scheme needs another digit then.
# libmain.so is built here; the other native libraries come from the official APK of the same upstream version.
# The signing key is this machine's debug key (~/.android/debug.keystore): every release must be signed with the same
# one, or the TV refuses the update.
set -euo pipefail
UP="$1"; N="$2"
[[ "$UP" =~ ^[0-9]+\.[0-9]+\.[0-9]$ ]] || { echo "upstream version x.y.z with z below 10: $UP" >&2; exit 1; }
[[ "$N" =~ ^[0-9]$ ]] || { echo "fork build 0-9: $N" >&2; exit 1; }
VER="$UP$N"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
[ -z "$(git status --porcelain --untracked-files=no)" ] || { echo "uncommitted changes: a release is built from a commit" >&2; exit 1; }
export ORIGIN_BUILD="${ORIGIN_BUILD:-$HOME/origin-build}"; OB="$ORIGIN_BUILD/android"
export JAVA_HOME="${JAVA_HOME:-/usr/lib/jvm/java-17-openjdk-amd64}" ANDROID_HOME="$OB/sdk" ANDROID_SDK_ROOT="$OB/sdk"
DL="$ORIGIN_BUILD/dl/$UP"; OFF="$DL/stremio-origin-androidtv-$UP.apk"; mkdir -p "$DL"
if [ ! -f "$OFF" ]; then
  curl -sSfL -o "$OFF" "https://github.com/stremio-origin/androidtv/releases/download/v$UP/stremio-origin-androidtv-$UP.apk"
  curl -sSfL -o "$OFF.sha256" "https://github.com/stremio-origin/androidtv/releases/download/v$UP/stremio-origin-androidtv-$UP.apk.sha256"
fi
[ "$(awk '{print $1}' "$OFF.sha256")" = "$(sha256sum "$OFF" | awk '{print $1}')" ] || { echo "official APK checksum mismatch" >&2; exit 1; }
tools/build.sh atv-arm64; tools/build.sh atv-armv7
for ABI in arm64-v8a armeabi-v7a; do
  J="androidtv/app/src/main/jniLibs/$ABI"; mkdir -p "$J"; rm -f "$J"/*.so
  unzip -q -o -j "$OFF" "lib/$ABI/*.so" -d "$J"; cp "build/atv-$ABI/libmain.so" "$J/libmain.so"
done
printf 'sdk.dir=%s\n' "$ANDROID_HOME" > androidtv/local.properties
SB_VERSION="$VER" "$OB/gradle-8.11.1/bin/gradle" -p androidtv assembleDebug --console=plain -q
mkdir -p dist; OUT="dist/stremio-origin-androidtv-$VER.apk"; cp androidtv/app/build/outputs/apk/debug/app-debug.apk "$OUT"
echo "$OUT  $(sha256sum "$OUT" | awk '{print $1}')"
