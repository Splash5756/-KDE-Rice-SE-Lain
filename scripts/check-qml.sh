#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
errors=0
checked=0

echo "[check] QML, JSON ve XML doğrulaması başlatılıyor..."

while IFS= read -r qml; do
    checked=$((checked + 1))
    if ! qmlformat "$qml" >/dev/null 2>&1; then
        echo "[FAIL] QML parse hatası: $qml" >&2
        qmlformat "$qml" >/dev/null || true
        errors=$((errors + 1))
    else
        echo "[OK]   ${qml#"$ROOT_DIR/"}"
    fi
done < <(find "$ROOT_DIR/shared" "$ROOT_DIR/widgets" "$ROOT_DIR/panels" "$ROOT_DIR/lockscreen" "$ROOT_DIR/wallpapers" -not -path '*/build/*' -type f -name '*.qml' 2>/dev/null | sort)

while IFS= read -r jf; do
    checked=$((checked + 1))
    if ! python3 -c 'import json,sys; json.load(open(sys.argv[1]))' "$jf" 2>/dev/null; then
        echo "[FAIL] JSON hatası: $jf" >&2
        errors=$((errors + 1))
    else
        echo "[OK]   ${jf#"$ROOT_DIR/"}"
    fi
done < <(find "$ROOT_DIR/shared" "$ROOT_DIR/widgets" "$ROOT_DIR/panels" "$ROOT_DIR/lockscreen" "$ROOT_DIR/themes" "$ROOT_DIR/wallpapers" -not -path '*/build/*' -type f -name '*.json' 2>/dev/null | sort)

while IFS= read -r xf; do
    checked=$((checked + 1))
    if ! python3 -c 'import xml.etree.ElementTree as ET, sys; ET.parse(sys.argv[1])' "$xf" 2>/dev/null; then
        echo "[FAIL] XML hatası: $xf" >&2
        errors=$((errors + 1))
    else
        echo "[OK]   ${xf#"$ROOT_DIR/"}"
    fi
done < <(find "$ROOT_DIR/shared" "$ROOT_DIR/widgets" "$ROOT_DIR/panels" "$ROOT_DIR/lockscreen" "$ROOT_DIR/wallpapers" -not -path '*/build/*' -type f -name '*.xml' 2>/dev/null | sort)

echo "[check] Toplam $checked dosya kontrol edildi, $errors hata."
exit "$errors"
