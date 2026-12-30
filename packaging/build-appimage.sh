#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APPDIR="$ROOT_DIR/build/AppDir"
OUT_APPIMAGE="$ROOT_DIR/M4mbaTask-x86_64.AppImage"
APPIMAGETOOL="${APPIMAGETOOL:-$(command -v appimagetool || true)}"

if [[ -z "$APPIMAGETOOL" ]]; then
    echo "error: appimagetool not found. Pass APPIMAGETOOL=/path/to/appimagetool-x86_64.AppImage" >&2
    exit 1
fi

echo "==> Building M4mbaTask..."
make -C "$ROOT_DIR" -j"$(nproc)"

echo "==> Assembling AppDir at $APPDIR..."
rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" \
         "$APPDIR/usr/lib" \
         "$APPDIR/usr/plugins" \
         "$APPDIR/usr/share/applications" \
         "$APPDIR/usr/share/icons/hicolor/256x256/apps" \
         "$APPDIR/usr/share/icons/hicolor/512x512/apps"

install -m 755 "$ROOT_DIR/M4mbaTask" "$APPDIR/usr/bin/M4mbaTask"
install -m 644 "$ROOT_DIR/packaging/M4mbaTask.desktop" "$APPDIR/usr/share/applications/M4mbaTask.desktop"
install -m 644 "$ROOT_DIR/packaging/M4mbaTask.desktop" "$APPDIR/M4mbaTask.desktop"
install -m 644 "$ROOT_DIR/packaging/M4mbaTask.png" "$APPDIR/usr/share/icons/hicolor/256x256/apps/M4mbaTask.png"
install -m 644 "$ROOT_DIR/packaging/M4mbaTask-512.png" "$APPDIR/usr/share/icons/hicolor/512x512/apps/M4mbaTask.png"
install -m 644 "$ROOT_DIR/packaging/M4mbaTask.png" "$APPDIR/M4mbaTask.png"
ln -sf M4mbaTask.png "$APPDIR/.DirIcon"

# Bundle Qt5 shared libraries
QT_LIBDIR="$(pkg-config --variable=libdir Qt5Core)"
for lib in \
    libQt5Core.so.5 \
    libQt5Gui.so.5 \
    libQt5Widgets.so.5 \
    libQt5DBus.so.5 \
    libQt5XcbQpa.so.5 \
    libQt5WaylandClient.so.5 \
    libQt5WaylandCompositor.so.5 \
    libQt5Network.so.5 \
    libQt5Svg.so.5 \
    libdouble-conversion.so.3 \
    libpcre2-16.so.0 \
    libicui18n.so.* \
    libicuuc.so.* \
    libicudata.so.*
do
    for f in "$QT_LIBDIR"/$lib; do
        if [[ -e "$f" ]]; then
            cp -aL "$f" "$APPDIR/usr/lib/"
        fi
    done
done

# Bundle Qt5 platform & integration plugins
QT_PLUGINS="$(pkg-config --variable=prefix Qt5Core)/lib64/qt5/plugins"
if [[ ! -d "$QT_PLUGINS" ]]; then
    QT_PLUGINS="$QT_LIBDIR/qt5/plugins"
fi

for pdir in platforms platformthemes wayland-graphics-integration-client wayland-shell-integration imageformats iconengines xcbglintegrations; do
    if [[ -d "$QT_PLUGINS/$pdir" ]]; then
        cp -a "$QT_PLUGINS/$pdir" "$APPDIR/usr/plugins/"
    fi
done

cat > "$APPDIR/AppRun" <<'EOF'
#!/usr/bin/env bash
HERE="$(dirname "$(readlink -f "$0")")"
export LD_LIBRARY_PATH="$HERE/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$HERE/usr/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="$HERE/usr/plugins/platforms"
exec "$HERE/usr/bin/M4mbaTask" "$@"
EOF
chmod +x "$APPDIR/AppRun"

echo "==> Packaging AppImage: $OUT_APPIMAGE..."
TOOL_ARGS=(--appimage-extract-and-run)
if [[ -n "${RUNTIME_FILE:-}" ]]; then
    TOOL_ARGS+=(--runtime-file "$RUNTIME_FILE")
fi
ARCH=x86_64 "$APPIMAGETOOL" "${TOOL_ARGS[@]}" "$APPDIR" "$OUT_APPIMAGE"
chmod +x "$OUT_APPIMAGE"
echo "==> Done! Built: $OUT_APPIMAGE"
ls -lh "$OUT_APPIMAGE"
