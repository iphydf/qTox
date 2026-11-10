#!/usr/bin/env bash
# Build a debuggable arm64 APK in CI's Android builder image with podman, and
# sign it with KEYSTORE (password KEYSTORE_PASS, default: the Android debug key)
# as BUILD_DIR/qtox.apk.
#
#   platform/android/build-apk.sh [IMAGE [BUILD_DIR]]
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
# Podman can't make this mount point inside the read-only mount of the checkout.
mkdir -p "$qtox/third_party/ci-tools"
sdk=${ANDROID_SDK_ROOT:?an Android SDK, for zipalign and apksigner}
tools=$(ls -d "$sdk"/build-tools/* | sort -V | tail -1)

# Suppress HardcodedDebugMode so release lint permits android:debuggable="true".
manifest=$build/AndroidManifest.xml
sed -e 's|<manifest xmlns:android="http://schemas.android.com/apk/res/android"|& xmlns:tools="http://schemas.android.com/tools"|' \
  -e 's/<application$/<application android:debuggable="true" tools:ignore="HardcodedDebugMode"/' \
  "$qtox/platform/android/qt-6.12/AndroidManifest.xml" >"$manifest"
grep -q 'android:debuggable="true"' "$manifest"

# With TOXCORE_ANDROID, use that toxcore (like our other apps), not the image's.
toxcore=()
if [ -n "${TOXCORE_ANDROID:-}" ]; then
  toxcore=(-v /nix/store:/nix/store:ro -e TOXCORE_PC="$(readlink -f "$TOXCORE_ANDROID/arm64-v8a")/lib/pkgconfig")
fi

# The image installs SQLCipher as sqlite3 without sqlcipher.pc. Generate
# sqlcipher.pc.
podman --cgroup-manager=cgroupfs run --rm --user root -e HOME=/tmp \
  -v "$qtox:/qtox:ro" \
  -v "$manifest:/qtox/platform/android/qt-6.12/AndroidManifest.xml:ro" \
  -v "$ci_tools:/qtox/third_party/ci-tools:ro" \
  "${toxcore[@]}" \
  -v "$build:/build" -w /qtox -e CMAKE_EXTRA="${CMAKE_EXTRA:-}" "$image" \
  sh -c 'P=$SYSROOT/usr/lib/pkgconfig
    if [ -n "${TOXCORE_PC:-}" ]; then
      U=$SYSROOT/usr
      rm -rf $U/include/tox $U/include/sodium $U/include/sodium.h $U/include/opus $U/include/vpx \
        $U/lib/libtoxcore.* $U/lib/libsodium.* $U/lib/libopus.* $U/lib/libvpx.* \
        $P/toxcore.pc $P/libsodium.pc $P/opus.pc $P/vpx.pc
      export PKG_CONFIG_PATH=$TOXCORE_PC:$PKG_CONFIG_PATH
    fi &&
    { [ -f $P/sqlcipher.pc ] || sed -e "s/^Name: SQLite$/Name: SQLCipher/" -e "s/^Libs: .*/& -lcrypto/" $P/sqlite3.pc >$P/sqlcipher.pc; } &&
    /opt/buildhome/android/qt/bin/qt-cmake -DCMAKE_BUILD_TYPE=Release -GNinja -B/build -H. -DGIT_VERSION=test $CMAKE_EXTRA >/build/configure.log 2>&1 &&
    cmake --build /build --target apk'

"$tools/zipalign" -f 4 "$build/android-build/build/outputs/apk/release/android-build-release-unsigned.apk" "$build/aligned.apk"
"$tools/apksigner" sign --ks "${KEYSTORE:-$HOME/.android/debug.keystore}" --ks-pass "pass:${KEYSTORE_PASS:-android}" \
  --out "$build/qtox.apk" "$build/aligned.apk"
echo "$build/qtox.apk"
