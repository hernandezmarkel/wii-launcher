#!/usr/bin/env bash
# Empaqueta SOLO el launcher (exe, manifests, fuentes, textos). Nunca instaladores de juegos ni servidor-mkw.
# Uso: empaquetar.sh <carpeta-build> <salida> [canal]
#   <salida>/ErronkaPorts-<versión>/              carpeta lista para copiar encima de una instalación
#   <salida>/ErronkaPorts-<versión>-actualizacion.zip   ZIP para instalación manual
# Con Gen5 enlazado (WL_GEN5_STATICLIB) añade licencias/ si existe <carpeta-build>/licencias.
#   <salida>/assets/                             archivos sueltos + update.txt (sin firmar) para la Release
set -euo pipefail
build="$1"; out="$2"; channel="${3:-}"
ver=$(cat "$build/version.txt")
if [ -z "$channel" ]; then case "$ver" in *-*) channel=beta ;; *) channel=stable ;; esac; fi
pkg="$out/ErronkaPorts-$ver"
rm -rf "$pkg" "$out/assets"
mkdir -p "$pkg/manifests" "$pkg/fonts" "$out/assets"
cp "$build/erronka-ports.exe" "$pkg/"
cp manifests/*.toml "$pkg/manifests/"
cp "$build"/fonts/Inter-Regular.ttf "$build"/fonts/Inter-SemiBold.ttf "$pkg/fonts/"
cp packaging/LEEME.txt packaging/LICENCIAS.txt CHANGELOG.md "$pkg/"
if [ -d "$build/licencias" ]; then
    mkdir -p "$pkg/licencias" && cp "$build"/licencias/* "$pkg/licencias/"
    # El updater solo transporta LICENCIAS.txt (lista cerrada de rutas): los textos completos van también dentro.
    for f in "$build"/licencias/*; do printf '

==== %s ====

' "$(basename "$f")" >> "$pkg/LICENCIAS.txt"; cat "$f" >> "$pkg/LICENCIAS.txt"; done
fi
bash tools/notas-version.sh "${ver}" > "$out/notas.txt"
"$build/wl_release.exe" pack "$pkg" "$out/assets" "$ver" "$channel" "$out/notas.txt"
if command -v zip > /dev/null; then
    (cd "$out" && rm -f "ErronkaPorts-$ver-actualizacion.zip" && zip -qr "ErronkaPorts-$ver-actualizacion.zip" "ErronkaPorts-$ver")
else  # Git Bash local sin zip
    (cd "$out" && rm -f "ErronkaPorts-$ver-actualizacion.zip" && powershell.exe -NoProfile -Command "Compress-Archive -Path 'ErronkaPorts-$ver' -DestinationPath 'ErronkaPorts-$ver-actualizacion.zip'")
fi
echo "paquete: $out/ErronkaPorts-$ver-actualizacion.zip ($(wc -c < "$out/ErronkaPorts-$ver-actualizacion.zip") bytes)"
