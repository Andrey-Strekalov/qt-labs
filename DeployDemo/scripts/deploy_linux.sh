#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="${1:-build/release}"
DIST_DIR="${2:-dist/linux}"

cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --parallel

rm -rf "$DIST_DIR"
cmake --install "$BUILD_DIR" --prefix "$DIST_DIR"

echo "Дерево с зависимостями готово: $DIST_DIR"
echo "Запуск: $DIST_DIR/bin/DeployDemo"

# Необязательный шаг: образ приложения сторонним инструментом.
# linuxdeploy --appdir AppDir \
#             --executable "$DIST_DIR/bin/DeployDemo" \
#             --desktop-file packaging/DeployDemo.desktop \
#             --icon-file icons/app.svg \
#             --plugin qt --output appimage
