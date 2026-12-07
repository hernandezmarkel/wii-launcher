param([string]$Tanda='recogida')
# Recogida real en la bola 7001 de la Ruta 19 (61,676): un objeto por caso y edición, con guardado.
$ErrorActionPreference='Stop'
$q='build-pokemon/qa-auditoria-combate'
$c="$q/campo"
$roms=@{'pokemon-black-2'="$env:LOCALAPPDATA/WiiLauncher/pokemon/cache/pokemon-black-2/06CE7DD3/rom.nds";
        'pokemon-white-2'="$env:LOCALAPPDATA/WiiLauncher/pokemon/cache/pokemon-white-2/EA70C572/rom.nds"}
$casos=@(@(663,'gen5-112/{ed}/paquete/expansion.g5rp'),@(664,'gen5-112/{ed}/paquete/expansion.g5rp'),
         @(665,'gen5-112/{ed}/paquete/expansion.g5rp'),@(666,'gen5-112/{ed}/paquete/expansion.g5rp'),
         @(672,'g5it-v5-107/{ed}/v5-qa/expansion.g5rp'),@(1023,'g5it-v5-107/{ed}/v5-qa/expansion.g5rp'))
$out=@()
foreach ($ed in 'pokemon-black-2','pokemon-white-2') {
    $estado="$c/estados/$ed-bola7001"
    New-Item -ItemType Directory -Force $estado | Out-Null
    Copy-Item "$q/g5it-v5-107/$ed/sano-671/firmware.bin" $estado
    py -3 "tools/campo/situar.py" "$q/g5it-v5-107/$ed/sano-671/save.bin" "$estado/save.bin" 61 677 0 | Out-Null
    foreach ($k in $casos) {
        $id=$k[0]; $base="$q/"+($k[1] -replace '\{ed\}',$ed)
        $pq="$c/paquetes/$ed-$id/expansion.g5rp"
        py -3 "tools/campo/dar.py" $roms[$ed] $base $pq "7001=$id" | Out-Null
        & "tools/campo/correr.ps1" -Name "$Tanda-$ed-$id" -State $estado -Patch $pq -Inputs "tools/campo/recoger.inputs" -Touches "tools/campo/pos.touches" -Ed $ed -Every 300 *> $null
        $run=(Get-ChildItem "$c/runs" -Directory -Filter "*-$Tanda-$ed-$id" | Sort-Object Name | Select-Object -Last 1).FullName; $r=(Get-Content "$run/summary.json" -Raw | ConvertFrom-Json).result
        $bolsa=py -3 "tools/campo/bolsa.py" "$run/state/save.bin" $id
        $out+="$ed $id | $r | $bolsa"
    }
}
$out
