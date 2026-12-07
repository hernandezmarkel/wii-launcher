# Gafa Protectora (672, Gen5 113) en campo, en las dos ediciones.
#   recoger: recogida en la bola 7001 de la Ruta 19 y guardado; informa del hueco de la bolsa.
#   ver:     recarga, abre la bolsa y baja -Abajo huecos hasta la Gafa.
#   dar:     igual que ver, se la da al primer Pokémon y guarda.
param([string]$Paso='recoger',[int]$Abajo=1)
$ErrorActionPreference='Stop'
$q='build-pokemon/qa-auditoria-combate'
$c="$q/campo"
$roms=@{'pokemon-black-2'="$env:LOCALAPPDATA/WiiLauncher/pokemon/cache/pokemon-black-2/06CE7DD3/rom.nds";
        'pokemon-white-2'="$env:LOCALAPPDATA/WiiLauncher/pokemon/cache/pokemon-white-2/EA70C572/rom.nds"}
function Run($name,$state,$pq,$in,$tc,$frames,$ed) {
    & tools/campo/correr.ps1 -Name $name -State $state -Patch $pq -Inputs $in -Touches $tc -Frames $frames -Ed $ed -Every 1000 -Gen5 gen5-gafa.exe -CacheDir cache-gafa *> $null
    (Get-ChildItem "$c/runs" -Directory -Filter "*-$name" | Sort-Object Name | Select-Object -Last 1).FullName }
function Ultimo($name) { (Get-ChildItem "$c/runs" -Directory -Filter "*-$name" | Sort-Object Name | Select-Object -Last 1).FullName }
foreach ($ed in 'pokemon-black-2','pokemon-white-2') {
    $pq="$c/paquetes/$ed-gafa/expansion.g5rp"
    if ($Paso -eq 'recoger') {
        py -3 tools/campo/dar.py $roms[$ed] "$q/gafa/$ed/paquete/expansion.g5rp" $pq 7001=672 | Out-Null
        $r=Run "gafa-recogida-$ed" "$c/estados/$ed-bola7001" $pq tools/campo/recoger.inputs tools/campo/pos.touches 8000 $ed
        "$ed recogida $((Get-Content "$r/summary.json" -Raw | ConvertFrom-Json).result) | $(py -3 tools/campo/bolsa.py "$r/state/save.bin" 672) | $r"
        continue
    }
    $estado="$(Ultimo "gafa-recogida-$ed")/state"
    $downs=0..($Abajo-1) | % { $f=5500+$_*40; "$f-$($f+4):down" }
    $dar2=Get-Content tools/campo/dar2.inputs
    $resto=$dar2 | Where-Object { [int]($_ -split '-')[0] -ge 5900 }
    $in="$c/gafa-$Paso-$ed.inputs"
    if ($Paso -eq 'ver') { ((Get-Content tools/campo/bolsa.inputs) + $downs) | Set-Content $in; $tc='tools/campo/bolsa.touches'; $fr=6200 }
    else { ((Get-Content tools/campo/bolsa.inputs) + $downs + $resto) | Set-Content $in; $tc='tools/campo/dar2.touches'; $fr=10800 }
    $r=Run "gafa-$Paso-$ed" $estado $pq $in $tc $fr $ed
    "$ed $Paso $((Get-Content "$r/summary.json" -Raw | ConvertFrom-Json).result) $r"
    if ($Paso -eq 'dar') { py -3 tools/campo/equipo.py "$r/state/save.bin"; py -3 tools/campo/bolsa.py "$r/state/save.bin" 672 }
}
