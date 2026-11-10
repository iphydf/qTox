#!/usr/bin/env bash
# Build a debuggable arm64 APK in CI's Android builder image with podman, and
# sign it with KEYSTORE (password KEYSTORE_PASS) as BUILD_DIR/qtox.apk.
#
#   KEYSTORE=key.jks KEYSTORE_PASS=... platform/android/build-apk.sh [IMAGE [BUILD_DIR]]
#
# CMAKE_EXTRA=-DQTOX_UI=widgets builds the Widgets UI. It needs TokTok/ci-tools
# in third_party/ci-tools (or CI_TOOLS), as CI has it, and zipalign and
# apksigner from an Android SDK (ANDROID_SDK_ROOT).
set -euo pipefail

qtox=$(cd "$(dirname "$0")/../.." && pwd)
image=${1:-ghcr.io/toktok/qtox:android-builder.arm64-v8a.release_6.12.0}
build=$(mkdir -p "${2:-$qtox/_build-android}" && cd "${2:-$qtox/_build-android}" && pwd)
ci_tools=${CI_TOOLS:-$qtox/third_party/ci-tools}
[ -d "$ci_tools/platform" ] || {
  echo "no TokTok/ci-tools in $ci_tools: clone it there or set CI_TOOLS" >&2
  exit 1
}
sdk=${ANDROID_SDK_ROOT:?an Android SDK, for zipalign and apksigner}
tools=$(ls -d "$sdk"/build-tools/* | sort -V | tail -1)

# Release lint refuses a written-in debuggable unless told it's meant
# (HardcodedDebugMode).
manifest=$build/AndroidManifest.xml
sed -e 's|<manifest xmlns:android="http://schemas.android.com/apk/res/android"|& xmlns:tools="http://schemas.android.com/tools"|' \
  -e 's/<application$/<application android:debuggable="true" tools:ignore="HardcodedDebugMode"/' \
  "$qtox/platform/android/qt-6.12/AndroidManifest.xml" >"$manifest"
grep -q 'android:debuggable="true"' "$manifest"

# SQLCipher in the image installs as sqlite3, with no sqlcipher.pc: make one.
podman --cgroup-manager=cgroupfs run --rm --user root -e HOME=/tmp \
  -v "$qtox:/qtox:ro" \
  -v "$manifest:/qtox/platform/android/qt-6.12/AndroidManifest.xml:ro" \
  -v "$ci_tools:/qtox/third_party/ci-tools:ro" \
  -v "$build:/build" -w /qtox -e CMAKE_EXTRA="${CMAKE_EXTRA:-}" "$image" \
  sh -c 'P=$SYSROOT/usr/lib/pkgconfig
    { [ -f $P/sqlcipher.pc ] || sed -e "s/^Name: SQLite$/Name: SQLCipher/" -e "s/^Libs: .*/& -lcrypto/" $P/sqlite3.pc >$P/sqlcipher.pc; } &&
    /opt/buildhome/android/qt/bin/qt-cmake -DCMAKE_BUILD_TYPE=Release -GNinja -B/build -H. -DGIT_VERSION=test $CMAKE_EXTRA >/build/configure.log 2>&1 &&
    cmake --build /build --target apk'

"$tools/zipalign" -f 4 "$build/android-build/build/outputs/apk/release/android-build-release-unsigned.apk" "$build/aligned.apk"
"$tools/apksigner" sign --ks "${KEYSTORE:?a keystore to sign with}" --ks-pass "pass:${KEYSTORE_PASS:?}" \
  --out "$build/qtox.apk" "$build/aligned.apk"
echo "$build/qtox.apk"
