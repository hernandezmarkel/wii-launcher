# Uso en campo de un objeto del equipo (caramelos, Mochi, chapas) sobre el primer Pokémon, en las dos ediciones (copias
# de QA de la Ruta 19). Parte de la recogida de objeto.ps1 (-Paso recoger) del mismo -Paquete; con -Nivel pone antes al
# primer Pokémon ese nivel y la experiencia -Experiencia (nivel.py). Abre la bolsa, baja -Abajo huecos, usa el objeto,
# cierra el mensaje y guarda. -Bolsillo toca antes ese número de veces el bolsillo siguiente (1: Medicinas). Muestra nivel, experiencia y valores individuales (iv.py) y lo que queda en la bolsa.
param([Parameter(Mandatory)][int]$Id, [Parameter(Mandatory)][string]$Paquete, [Parameter(Mandatory)][string]$Gen5,
      [Parameter(Mandatory)][string]$CacheDir, [int]$Abajo=9, [string]$Nombre='uso', [int]$Nivel=0, [int]$Experiencia=0,
      [int]$Bolsillo=0)
$ErrorActionPreference='Stop'
$q='build-pokemon/qa-auditoria-combate'
$c="$q/campo"
foreach ($ed in 'pokemon-black-2','pokemon-white-2') {
    $pq="$c/paquetes/$ed-$Paquete/expansion.g5rp"
    $estado="$((Get-ChildItem "$c/runs" -Directory -Filter "*-$Paquete-recogida-$ed" | Sort-Object Name | Select-Object -Last 1).FullName)/state"
    if ($Nivel) {
        $nuevo="$c/estados/$ed-$Paquete-$Nombre"
        New-Item -ItemType Directory -Force $nuevo | Out-Null
        Copy-Item "$estado/firmware.bin" $nuevo -Force
        py -3 tools/campo/nivel.py "$estado/save.bin" "$nuevo/save.bin" $Nivel $Experiencia | Out-Null
        $estado=$nuevo
    }
    $downs=0..($Abajo-1) | % { $f=5500+$_*40; "$f-$($f+4):down" }
    # Objeto, «Usar», primer Pokémon; dos A para cerrar el mensaje; después, guardar.
    $uso=@('5900-5905:a','6000-6005:a','6150-6155:a','7000-7005:a','7300-7305:a')
    $guardar=@('9800-9805:b','10100-10105:b','10400-10405:b','10700-10708:x','11900-11908:a','12500-12508:a','13100-13108:a')
    $in="$c/$Paquete-$Nombre-$ed.inputs"
    ((Get-Content tools/campo/bolsa.inputs) + $downs + $uso + $guardar) | Set-Content $in
    $tc="$c/$Paquete-$Nombre.touches"
    # El bolsillo siguiente se toca en la barra de abajo (bolsa-medicinas.touches).
    (@('4600-4607:60:92') + @(0..($Bolsillo-1) | ? { $Bolsillo } | % { $f=5100+$_*100; "$f-$($f+5):128:180" }) +
     @('11300-11307:60:142')) | Set-Content $tc
    & tools/campo/correr.ps1 -Name "$Paquete-$Nombre-$ed" -State $estado -Patch $pq -Inputs $in -Touches $tc -Frames 14000 -Ed $ed -Every 500 -Gen5 $Gen5 -CacheDir $CacheDir *> $null
    $r=(Get-ChildItem "$c/runs" -Directory -Filter "*-$Paquete-$Nombre-$ed" | Sort-Object Name | Select-Object -Last 1).FullName
    "$ed $((Get-Content "$r/summary.json" -Raw | ConvertFrom-Json).result) $r"
    py -3 tools/campo/iv.py "$r/state/save.bin"
    py -3 tools/campo/bolsa.py "$r/state/save.bin" $Id
}