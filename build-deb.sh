#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PACKAGE=uflang
VERSION="${1:-1.0.0}"
MAINTAINER="${MAINTAINER:-Alessandro Ubriaco <aubriaco@solusek.com>}"
JOBS="${JOBS:-$(nproc)}"

for cmd in cmake c++ dpkg dpkg-deb dpkg-architecture dpkg-shlibdeps ctest; do
    command -v "$cmd" >/dev/null || { echo "Missing tool: $cmd. Install build-essential cmake dpkg-dev." >&2; exit 1; }
done
[[ -f "$ROOT/CMakeLists.txt" ]] || { echo 'Place this script in the UFL project root.' >&2; exit 1; }
dpkg --validate-version "$VERSION"
[[ "$VERSION" != */* ]] || exit 1
ARCH="$(dpkg --print-architecture)"
WORK="$(mktemp -d)"
trap 'rm -rf -- "$WORK"' EXIT
BUILD="$WORK/build"
STAGE="$WORK/package"
OUT="$ROOT/dist"

cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build "$BUILD" --config Release --parallel "$JOBS"
(cd "$BUILD" && ctest -C Release --output-on-failure)

BIN="$BUILD/bin/Release"
LIB="$STAGE/usr/lib/$PACKAGE"
DOC="$STAGE/usr/share/doc/$PACKAGE"
install -d "$STAGE/DEBIAN" "$STAGE/usr/bin" "$LIB/lib" "$DOC" "$OUT"
install -m 0755 "$BIN/ufi" "$LIB/ufi"
install -m 0644 "$BIN/lib/fileio.uflib" "$LIB/lib/fileio.uflib"
install -m 0644 "$BIN/lib/fileio.ufdir" "$LIB/lib/fileio.ufdir"
ln -s "../lib/$PACKAGE/ufi" "$STAGE/usr/bin/ufi"
install -m 0644 "$ROOT/README.md" "$ROOT/doc/UFL.html" "$DOC/"
cp -R "$ROOT/doc/inc" "$ROOT/examples" "$DOC/"
chmod -R a+rX "$DOC"

# Generate dependencies from the actual ELF binaries.
mkdir -p "$WORK/debian"
cat > "$WORK/debian/control" <<CONTROL
Source: $PACKAGE
Section: interpreters
Priority: optional
Maintainer: $MAINTAINER

Package: $PACKAGE
Architecture: any
Description: Ubriaco's Functional Language interpreter
CONTROL
DEPS="$(cd "$WORK" && dpkg-shlibdeps -l"/usr/lib/$(dpkg-architecture -qDEB_HOST_MULTIARCH)" -O -e"$LIB/ufi" -e"$LIB/lib/fileio.uflib")"
DEPS="${DEPS#shlibs:Depends=}"
SIZE="$(du -sk "$STAGE/usr" | cut -f1)"
cat > "$STAGE/DEBIAN/control" <<CONTROL
Package: $PACKAGE
Version: $VERSION
Section: interpreters
Priority: optional
Architecture: $ARCH
Maintainer: $MAINTAINER
Installed-Size: $SIZE
Depends: $DEPS
Description: Ubriaco's Functional Language interpreter
 UFI is a C++ interpreter for UFL, including the native Linux file I/O
 extension, language documentation and example scripts.
CONTROL
chmod 0755 "$STAGE/DEBIAN"
chmod 0644 "$STAGE/DEBIAN/control"
DEST="$OUT/${PACKAGE}_${VERSION//:/%3a}_${ARCH}.deb"
dpkg-deb --root-owner-group --build "$STAGE" "$DEST"
dpkg-deb --info "$DEST"
printf '\nPackage created: %s\nInstall: sudo apt install %q\n' "$DEST" "$DEST"
