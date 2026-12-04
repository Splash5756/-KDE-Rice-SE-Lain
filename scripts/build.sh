#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
PKG_DIR="$BUILD_DIR/packages"
SHARED_QML="$ROOT_DIR/shared/qml"

echo "[build] C++20 bileşenleri derleniyor..."
make -C "$ROOT_DIR" -j"$(nproc)"

discover_packages() {
    local base
    for base in "$ROOT_DIR/widgets" "$ROOT_DIR/panels"; do
        [[ -d "$base" ]] || continue
        for dir in "$base"/*; do
            [[ -f "$dir/metadata.json" ]] && echo "$dir"
        done
    done
}

stage_one() {
    local src="$1"
    local name
    name="$(basename "$src")"
    local dst="$PKG_DIR/$name"

    rm -rf "$dst"
    mkdir -p "$dst"
    cp -a "$src"/. "$dst"/

    if [[ -d "$dst/contents/ui" ]]; then
        rm -rf "$dst/contents/ui/splashy"
        mkdir -p "$dst/contents/ui/splashy"
        cp -a "$SHARED_QML"/. "$dst/contents/ui/splashy"/
        cp -f "$BUILD_DIR/lib/libsplashycore.so" "$dst/contents/ui/splashy/libsplashycore.so"
    fi

    echo "[build] Paketlendi: $name"
}

target="${1:-all}"
mkdir -p "$PKG_DIR"

if [[ "$target" == "all" ]]; then
    while IFS= read -r pkg; do
        stage_one "$pkg"
    done < <(discover_packages)
else
    if [[ -f "$ROOT_DIR/widgets/$target/metadata.json" ]]; then
        stage_one "$ROOT_DIR/widgets/$target"
    elif [[ -f "$ROOT_DIR/panels/$target/metadata.json" ]]; then
        stage_one "$ROOT_DIR/panels/$target"
    else
        echo "[build] Hata: '$target' widgets/ veya panels/ içinde bulunamadı." >&2
        exit 1
    fi
fi
