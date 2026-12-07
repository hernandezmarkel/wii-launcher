# Uso en campo de un objeto evolutivo nuevo, en las dos ediciones (copias de QA de la Ruta 19). Solo QA: el Charizard
# del equipo recibe en su primer hueco de evolución el método -Metodo con el objeto -Id hacia el archivo -Destino
# (evo-qa.py). Parte de la recogida de objeto.ps1 (-Paso recoger) del mismo -Paquete, abre la bolsa, baja -Abajo
# huecos, usa el objeto sobre el primer Pokémon, deja correr la evolución y guarda. -Parametro pone otro objeto en la
# evolución (prueba negativa: el objeto usado no debe tener efecto ni gastarse).
param([Parameter(Mandatory)][int]$Id, [Parameter(Mandatory)][string]$Paquete, [Parameter(Mandatory)][int]$Destino,
      [Parameter(Mandatory)][string]$Gen5, [Parameter(Mandatory)][string]$CacheDir, [int]$Abajo=9, [int]$Metodo=8,
      [string]$Nombre='evolucion', [int]$Parametro=0)
$ErrorActionPreference='Stop'
$q='build-pokemon/qa-auditoria-combate'
$c="$q/campo"
$roms=@{'pokemon-black-2'="$env:LOCALAPPDATA/WiiLauncher/pokemon/cache/pokemon-black-2/06CE7DD3/rom.nds";
        'pokemon-white-2'="$env:LOCALAPPDATA/WiiLauncher/pokemon/cache/pokemon-white-2/EA70C572/rom.nds"}
foreach ($ed in 'pokemon-black-2','pokemon-white-2') {
    $pq="$c/paquetes/$ed-$Paquete-$Nombre/expansion.g5rp"
    py -3 tools/campo/evo-qa.py $roms[$ed] "$c/paquetes/$ed-$Paquete/expansion.g5rp" $pq "6=$($Metodo):$(if ($Parametro) { $Parametro } else { $Id }):$Destino" | Out-Null
    $estado="$((Get-ChildItem "$c/runs" -Directory -Filter "*-$Paquete-recogida-$ed" | Sort-Object Name | Select-Object -Last 1).FullName)/state"
    $downs=0..($Abajo-1) | % { $f=5500+$_*40; "$f-$($f+4):down" }
    # Objeto, «Usar», primer Pokémon; la evolución avanza sola con A cada 300 fotogramas; después, guardar.
    $uso=@('5900-5905:a','6000-6005:a','6150-6155:a') + (0..7 | % { $f=7000+$_*300; "$f-$($f+5):a" })
    $guardar=@('9800-9805:b','10100-10105:b','10400-10405:b','10700-10708:x','11900-11908:a','12500-12508:a','13100-13108:a')
    $in="$c/$Paquete-$Nombre-$ed.inputs"
    ((Get-Content tools/campo/bolsa.inputs) + $downs + $uso + $guardar) | Set-Content $in
    $tc="$c/$Paquete-$Nombre.touches"
    @('4600-4607:60:92','11300-11307:60:142') | Set-Content $tc
    & tools/campo/correr.ps1 -Name "$Paquete-$Nombre-$ed" -State $estado -Patch $pq -Inputs $in -Touches $tc -Frames 14000 -Ed $ed -Every 500 -Gen5 $Gen5 -CacheDir $CacheDir *> $null
    $r=(Get-ChildItem "$c/runs" -Directory -Filter "*-$Paquete-$Nombre-$ed" | Sort-Object Name | Select-Object -Last 1).FullName
    "$ed $((Get-Content "$r/summary.json" -Raw | ConvertFrom-Json).result) $r"
    py -3 tools/campo/equipo.py "$r/state/save.bin"
    py -3 tools/campo/bolsa.py "$r/state/save.bin" $Id
}
