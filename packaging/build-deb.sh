#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="0.1.0"
PKG_NAME="m4mbatask"
ARCH="amd64"
WORK_DIR="$ROOT_DIR/build/deb"
DATA_DIR="$WORK_DIR/data"
CTRL_DIR="$WORK_DIR/control"
OUT_DEB="$ROOT_DIR/M4mbaTask_${VERSION}_${ARCH}.deb"

echo "==> Building M4mbaTask..."
make -C "$ROOT_DIR" -j"$(nproc)"

echo "==> Assembling Debian package tree..."
rm -rf "$WORK_DIR"
mkdir -p "$DATA_DIR/usr/bin" \
         "$DATA_DIR/usr/share/applications" \
         "$DATA_DIR/usr/share/icons/hicolor/256x256/apps" \
         "$DATA_DIR/usr/share/icons/hicolor/512x512/apps" \
         "$CTRL_DIR"

install -m 755 "$ROOT_DIR/M4mbaTask" "$DATA_DIR/usr/bin/M4mbaTask"
install -m 644 "$ROOT_DIR/packaging/M4mbaTask.desktop" "$DATA_DIR/usr/share/applications/M4mbaTask.desktop"
install -m 644 "$ROOT_DIR/packaging/M4mbaTask.png" "$DATA_DIR/usr/share/icons/hicolor/256x256/apps/M4mbaTask.png"
install -m 644 "$ROOT_DIR/packaging/M4mbaTask-512.png" "$DATA_DIR/usr/share/icons/hicolor/512x512/apps/M4mbaTask.png"

INSTALLED_SIZE="$(du -sk "$DATA_DIR" | awk '{print $1}')"

cat > "$CTRL_DIR/control" <<EOF
Package: ${PKG_NAME}
Version: ${VERSION}
Section: utils
Priority: optional
Architecture: ${ARCH}
Installed-Size: ${INSTALLED_SIZE}
Depends: libqt5widgets5, libqt5gui5, libqt5network5, libqt5core5a, libstdc++6, libc6
Maintainer: m4mba
Description: M4mbaTask system and process monitor
 A sleek Qt 5 Linux task manager with CPU, GPU (NVML/DRM), Memory,
 Disks, Network, Thermals, Processes, and System views, featuring
 Tokyo Night and anime-inspired themes.
EOF

cat > "$CTRL_DIR/postinst" <<'EOF'
#!/bin/sh
set -e
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f -t /usr/share/icons/hicolor >/dev/null 2>&1 || true
fi
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database /usr/share/applications >/dev/null 2>&1 || true
fi
exit 0
EOF
chmod 755 "$CTRL_DIR/postinst"

cat > "$CTRL_DIR/postrm" <<'EOF'
#!/bin/sh
set -e
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f -t /usr/share/icons/hicolor >/dev/null 2>&1 || true
fi
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database /usr/share/applications >/dev/null 2>&1 || true
fi
exit 0
EOF
chmod 755 "$CTRL_DIR/postrm"

echo "2.0" > "$WORK_DIR/debian-binary"
tar --owner=0 --group=0 -C "$CTRL_DIR" -czf "$WORK_DIR/control.tar.gz" .
tar --owner=0 --group=0 -C "$DATA_DIR" -cJf "$WORK_DIR/data.tar.xz" .

rm -f "$OUT_DEB"
ar rcs "$OUT_DEB" "$WORK_DIR/debian-binary" "$WORK_DIR/control.tar.gz" "$WORK_DIR/data.tar.xz"

echo "==> Done! Built: $OUT_DEB"
ls -lh "$OUT_DEB"
ar t "$OUT_DEB"
