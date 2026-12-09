#!/usr/bin/env bash
# Paquete completo para quien empieza de cero: launcher + instaladores de los juegos + servidor de Mario Kart LAN.
# Los instaladores NO están en el repo: se publican aparte (release «instaladores-AAAA-MM-DD», ver
# packaging/instaladores.lock) y aquí se comprueba su SHA-256 antes de usarlos. El updater nunca los descarga ni los
# actualiza: solo viajan en este ZIP de primera instalación.
# Uso: paquete-completo.sh <salida-de-empaquetar.sh> <instaladores.zip>
set -euo pipefail
out="$1"; inst_zip="$2"
ver=$(ls -d "$out"/ErronkaPorts-*/ | head -1 | sed 's#.*/ErronkaPorts-\(.*\)/#\1#')
want=$(sed -n 's/^sha256=//p' packaging/instaladores.lock)
echo "$want  $inst_zip" | sha256sum -c -
full="$out/ErronkaPorts-$ver-completo"
rm -rf "$full"
cp -r "$out/ErronkaPorts-$ver" "$full"
unzip -q "$inst_zip" -d "$full"
# Nada privado ni datos del juego (el servidor los crea en el primer arranque).
for bad in servidor-mkw/pgdata servidor-mkw/pgpass.local servidor-mkw/pg.log servidor-mkw/run servidor-mkw/wfc-server/config.xml; do
    [ ! -e "$full/$bad" ] || { echo "ERROR: $bad no debe ir en el paquete"; exit 1; }
done
if find "$full" -type f \( -iname '*.iso' -o -iname '*.wbfs' -o -iname '*.rvz' -o -iname '*.wia' -o -iname '*.dol' -o -iname '*.rel' \) | grep -q .; then
    echo "ERROR: hay archivos de disco o del juego en el paquete"; exit 1
fi
# Manifiesto aparte de los instaladores pequeños (MP9, Wii Party) para que el launcher (>= beta.4) los actualice solo.
case "$ver" in *-*) channel=beta ;; *) channel=stable ;; esac
"$out/wl_release.exe" pack-installers "$full" "$out/assets" "$ver" "$channel"
if command -v zip > /dev/null; then
    (cd "$out" && rm -f "ErronkaPorts-$ver-completo.zip" && zip -qr -9 "ErronkaPorts-$ver-completo.zip" "ErronkaPorts-$ver-completo")
else
    (cd "$out" && rm -f "ErronkaPorts-$ver-completo.zip" && powershell.exe -NoProfile -Command "Compress-Archive -Path 'ErronkaPorts-$ver-completo' -DestinationPath 'ErronkaPorts-$ver-completo.zip'")
fi
rm -rf "$full"
echo "paquete completo: $out/ErronkaPorts-$ver-completo.zip ($(wc -c < "$out/ErronkaPorts-$ver-completo.zip") bytes)"
