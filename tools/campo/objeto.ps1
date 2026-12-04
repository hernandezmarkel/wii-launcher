# Obtención en campo de un objeto equipable nuevo, en las dos ediciones (copias de QA de la Ruta 19).
#   recoger: recogida en la bola 7001 y guardado; informa del hueco de la bolsa.
#   ver:     recarga, abre la bolsa y baja -Abajo huecos hasta el objeto.
#   dar:     igual que ver, se lo da al primer Pokémon y guarda.
# -Paquete es la carpeta de build-pokemon/qa-auditoria-combate con <edición>/paquete/expansion.g5rp.
param([Parameter(Mandatory)][int]$Id, [Parameter(Mandatory)][string]$Paquete, [Parameter(Mandatory)][string]$Gen5,
      [Parameter(Mandatory)][string]$CacheDir, [string]$Paso='recoger', [int]$Abajo=1)
$ErrorActionPreference='Stop'
$q='build-pokemon/qa-auditoria-combate'
$c="$q/campo"
$roms=@{'pokemon-black-2'="$env:LOCALAPPDATA/WiiLauncher/pokemon/cache/pokemon-black-2/06CE7DD3/rom.nds";
        'pokemon-white-2'="$env:LOCALAPPDATA/WiiLauncher/pokemon/cache/pokemon-white-2/EA70C572/rom.nds"}
function Run($name,$state,$pq,$in,$tc,$frames,$ed) {
    & tools/campo/correr.ps1 -Name $name -State $state -Patch $pq -Inputs $in -Touches $tc -Frames $frames -Ed $ed -Every 1000 -Gen5 $Gen5 -CacheDir $CacheDir *> $null
    (Get-ChildItem "$c/runs" -Directory -Filter "*-$name" | Sort-Object Name | Select-Object -Last 1).FullName }
function Ultimo($name) { (Get-ChildItem "$c/runs" -Directory -Filter "*-$name" | Sort-Object Name | Select-Object -Last 1).FullName }
foreach ($ed in 'pokemon-black-2','pokemon-white-2') {
    $pq="$c/paquetes/$ed-$Paquete/expansion.g5rp"
    if ($Paso -eq 'recoger') {
        py -3 tools/campo/dar.py $roms[$ed] "$q/$Paquete/$ed/paquete/expansion.g5rp" $pq "7001=$Id" | Out-Null
        $r=Run "$Paquete-recogida-$ed" "$c/estados/$ed-bola7001" $pq tools/campo/recoger.inputs tools/campo/pos.touches 8000 $ed
        "$ed recogida $((Get-Content "$r/summary.json" -Raw | ConvertFrom-Json).result) | $(py -3 tools/campo/bolsa.py "$r/state/save.bin" $Id) | $r"
        continue
    }
    $estado="$(Ultimo "$Paquete-recogida-$ed")/state"
    $downs=0..($Abajo-1) | % { $f=5500+$_*40; "$f-$($f+4):down" }
    $resto=Get-Content tools/campo/dar2.inputs | Where-Object { [int]($_ -split '-')[0] -ge 5900 }
    $in="$c/$Paquete-$Paso-$ed.inputs"
    if ($Paso -eq 'ver') { ((Get-Content tools/campo/bolsa.inputs) + $downs) | Set-Content $in; $tc='tools/campo/bolsa.touches'; $fr=6200 }
    else { ((Get-Content tools/campo/bolsa.inputs) + $downs + $resto) | Set-Content $in; $tc='tools/campo/dar2.touches'; $fr=10800 }
    $r=Run "$Paquete-$Paso-$ed" $estado $pq $in $tc $fr $ed
    "$ed $Paso $((Get-Content "$r/summary.json" -Raw | ConvertFrom-Json).result) $r"
    if ($Paso -eq 'dar') { py -3 tools/campo/equipo.py "$r/state/save.bin"; py -3 tools/campo/bolsa.py "$r/state/save.bin" $Id }
}
