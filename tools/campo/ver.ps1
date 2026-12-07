# Recarga cada partida de la tanda de recogida, abre la bolsa y se coloca sobre el objeto recogido.
$ErrorActionPreference='Stop'
$c='build-pokemon/qa-auditoria-combate/campo'
$base=Get-Content "tools/campo/bolsa.inputs"
foreach ($ed in 'pokemon-black-2','pokemon-white-2') {
    foreach ($id in 663,664,665,666,672,1023) {
        $run=(Get-ChildItem "$c/runs" -Directory -Filter "*-recogida-$ed-$id" | Sort-Object Name | Select-Object -Last 1).FullName
        $keys = if ($id -gt 671) { (0..2 | % { $f=5600+$_*40; "$f-$($f+4):down" }) } else { 0..8 | % { $f=5500+$_*40; "$f-$($f+4):down" } }
        $in="$c/ver-$ed-$id.inputs"
        ($base + $keys) | Set-Content $in
        & "tools/campo/correr.ps1" -Name "ver-$ed-$id" -State "$run/state" -Patch "$c/paquetes/$ed-$id/expansion.g5rp" -Inputs $in -Touches $(if ($id -gt 671) { "tools/campo/bolsa-medicinas.touches" } else { "tools/campo/bolsa.touches" }) -Frames 6000 -Ed $ed -Every 3000 *> $null
        $v=(Get-ChildItem "$c/runs" -Directory -Filter "*-ver-$ed-$id" | Sort-Object Name | Select-Object -Last 1).FullName
        "$ed $id $((Get-Content "$v/summary.json" -Raw | ConvertFrom-Json).result) $v"
    }
}
