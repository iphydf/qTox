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

git_version=${GIT_VERSION:-$(git -C "$qtox" rev-parse HEAD 2>/dev/null || echo test)}
git_describe=${GIT_DESCRIBE:-$(git -C "$qtox" describe --tags --always 2>/dev/null || echo Nightly)}

# With TOXCORE_ANDROID, use that toxcore (like our other apps), not the image's.
toxcore=()
if [ -n "${TOXCORE_ANDROID:-}" ]; then
  toxcore=(-v /nix/store:/nix/store:ro -e TOXCORE_PC="$(readlink -f "$TOXCORE_ANDROID/arm64-v8a")/lib/pkgconfig")
fi

# The image installs SQLCipher as sqlite3 without sqlcipher.pc. Generate
# sqlcipher.pc. When the image provides a Fil-C cross toolchain
# (FILC_TOOLCHAIN_FILE), also build the headless Fil-C Tox service and bundle it
# as libtoxservice.so.
container=${CONTAINER_TOOL:-}
if [ -z "$container" ]; then
  if command -v podman >/dev/null 2>&1; then
    container=podman
  else
    container=docker
  fi
fi
run_args=(run --rm --user root -e HOME=/tmp)
if [ "$container" = podman ]; then
  run_args=(--cgroup-manager=cgroupfs "${run_args[@]}")
fi

"$container" "${run_args[@]}" \
  -v "$qtox:/qtox:ro" \
  -v "$manifest:/qtox/platform/android/qt-6.12/AndroidManifest.xml:ro" \
  -v "$ci_tools:/qtox/third_party/ci-tools:ro" \
  "${toxcore[@]}" \
  -v "$build:/build" -w /qtox \
  -e GIT_VERSION="$git_version" \
  -e GIT_DESCRIBE="$git_describe" \
  -e CMAKE_EXTRA="${CMAKE_EXTRA:-}" "$image" \
  sh -c 'set -e
    P=$SYSROOT/usr/lib/pkgconfig
    if [ -n "${TOXCORE_PC:-}" ]; then
      U=$SYSROOT/usr
      rm -rf $U/include/tox $U/include/sodium $U/include/sodium.h $U/include/opus $U/include/vpx \
        $U/lib/libtoxcore.* $U/lib/libsodium.* $U/lib/libopus.* $U/lib/libvpx.* \
        $P/toxcore.pc $P/libsodium.pc $P/opus.pc $P/vpx.pc
      export PKG_CONFIG_PATH=$TOXCORE_PC:$PKG_CONFIG_PATH
    fi
    { [ -f $P/sqlcipher.pc ] || sed -e "s/^Name: SQLite$/Name: SQLCipher/" -e "s/^Libs: .*/& -lcrypto/" $P/sqlite3.pc >$P/sqlcipher.pc; }

    SERVICE_EXTRA=""
    if [ -n "${FILC_TOOLCHAIN_FILE:-}" ] && [ -x "${FILC_QT_DIR:-}/bin/qt-cmake" ]; then
      PKG_CONFIG_PATH=$FILC_SYSROOT/lib/pkgconfig \
      PKG_CONFIG_LIBDIR=$FILC_SYSROOT/lib/pkgconfig \
        "$FILC_QT_DIR/bin/qt-cmake" \
        -DCMAKE_BUILD_TYPE=Release \
        -GNinja \
        -B/build/filc-service \
        -H. \
        -DQTOX_UI=service \
        -DBUILD_TESTING=OFF \
        -DSMILEYS=OFF \
        -DSPELL_CHECK=OFF \
        -DPLATFORM_EXTENSIONS=OFF \
        -DUPDATE_CHECK=OFF \
        -DGIT_VERSION="$GIT_VERSION" \
        -DGIT_DESCRIBE="$GIT_DESCRIBE" >/build/filc-configure.log 2>&1
      cmake --build /build/filc-service --target qtox
      cp /build/filc-service/qtox /build/filc-service/libtoxservice.so
      /opt/filc-aarch64/bin/aarch64-unknown-linux-gnu-strip /build/filc-service/libtoxservice.so
      SERVICE_EXTRA="-DQTOX_ANDROID_SERVICE_BIN=/build/filc-service/libtoxservice.so"
    fi

    /opt/buildhome/android/qt/bin/qt-cmake -DCMAKE_BUILD_TYPE=Release -GNinja -B/build -H. -DGIT_VERSION="$GIT_VERSION" -DGIT_DESCRIBE="$GIT_DESCRIBE" $SERVICE_EXTRA $CMAKE_EXTRA >/build/configure.log 2>&1
    cmake --build /build --target apk'

"$tools/zipalign" -f 4 "$build/android-build/build/outputs/apk/release/android-build-release-unsigned.apk" "$build/aligned.apk"
"$tools/apksigner" sign --ks "${KEYSTORE:-$HOME/.android/debug.keystore}" --ks-pass "pass:${KEYSTORE_PASS:-android}" \
  --out "$build/qtox.apk" "$build/aligned.apk"
echo "$build/qtox.apk"
