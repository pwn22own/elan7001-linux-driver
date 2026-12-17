#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build"
SRC="$BUILD/libfprint"
SIFT="$ROOT/src/sift"
UPSTREAM="https://gitlab.freedesktop.org/libfprint/libfprint.git"
COMMIT="$(cat "$ROOT/patches/upstream-commit.txt")"

mkdir -p "$BUILD"

echo "=== Checking dependencies ==="

for cmd in git gcc g++ meson ninja pkg-config; do
    command -v "$cmd" >/dev/null || {
        echo "Missing dependency: $cmd"
        exit 1
    }
done

pkg-config --exists opencv5 || {
    echo "OpenCV 5 development files required"
    exit 1
}

echo "=== Building native SIFT library ==="

g++ -O3 -std=c++17 -fPIC -shared \
    $(pkg-config --cflags opencv5) \
    "$SIFT/elan_sift_api.cpp" \
    -Wl,--as-needed \
    -lopencv_features \
    -lopencv_geometry \
    -lopencv_imgcodecs \
    -lopencv_imgproc \
    -lopencv_core \
    -o "$BUILD/libelan-sift.so"

echo "=== Preparing libfprint ==="

if [ ! -d "$SRC/.git" ]; then
    git clone "$UPSTREAM" "$SRC"
fi

git -C "$SRC" checkout --detach "$COMMIT"

if git -C "$SRC" apply --check \
    "$ROOT/patches/libfprint-elan7001.patch"; then

    git -C "$SRC" apply \
        "$ROOT/patches/libfprint-elan7001.patch"

elif git -C "$SRC" apply --reverse --check \
    "$ROOT/patches/libfprint-elan7001.patch"; then

    echo "Patch already applied"

else
    echo "Patch conflict"
    exit 1
fi

git -C "$SRC" diff --check

echo "=== Configuring libfprint ==="

if [ ! -f "$SRC/build-elan/build.ninja" ]; then
    meson setup "$SRC/build-elan" "$SRC" \
        --prefix=/usr \
        --buildtype=release \
        -Ddrivers=elanspi,aes3500,aes4000 \
        -Dintrospection=false \
        -Ddoc=false \
        -Dinstalled-tests=false \
        -Dgtk-examples=false \
        -Dudev_rules=disabled \
        -Dudev_hwdb=disabled
fi

echo "=== Compiling libfprint ==="

meson compile -C "$SRC/build-elan"

echo "=== Collecting libraries ==="

cp "$SRC/build-elan/libfprint/libfprint-2.so.2.0.0" \
    "$BUILD/"

ln -sfn libfprint-2.so.2.0.0 \
    "$BUILD/libfprint-2.so.2"

ln -sfn libfprint-2.so.2 \
    "$BUILD/libfprint-2.so"

echo "=== Build complete ==="

ls -lh "$BUILD/"*.so*

echo "=== Runtime dependencies ==="

ldd "$BUILD/libelan-sift.so"
ldd "$BUILD/libfprint-2.so.2.0.0"
