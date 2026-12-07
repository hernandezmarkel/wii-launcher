# Repite el combate con la semilla recogida, lo termina pulsando A y guarda en el campo.
$ErrorActionPreference='Stop'
$c='build-pokemon/qa-auditoria-combate/campo'
foreach ($e in @(@('b2','pokemon-black-2'),@('w2','pokemon-white-2'))) {
    $d="$c/combate/$($e[0])-semilla-electro-recogida"
    $prev=(Get-ChildItem $d -Directory | Sort-Object Name | Select-Object -First 1).FullName
    $in="$c/terminar-$($e[0]).inputs"
    $a = for ($f=15400; $f -lt 34000; $f+=150) { "$f-$($f+5):a" }
    ((Get-Content "$prev/replay.inputs") + $a + @('34600-34608:b','35000-35008:b','35600-35608:x','37000-37008:a','37600-37608:a','38200-38208:a')) | Set-Content $in
    $t="$c/terminar-$($e[0]).touches"
    ((Get-Content "$d/replay.touches") + @('36200-36207:60:142')) | Set-Content $t
    & "tools/campo/correr.ps1" -Name "terminar-$($e[0])" -State "$c/estados/$($e[0])-combate-663" -Patch "$d/fixture.g5rp" -Inputs $in -Touches $t -Frames 39000 -Ed $e[1] -Every 1000 *> $null
    $v=(Get-ChildItem "$c/runs" -Directory -Filter "*-terminar-$($e[0])" | Sort-Object Name | Select-Object -Last 1).FullName
    "$($e[0]) $((Get-Content "$v/summary.json" -Raw | ConvertFrom-Json).result) $v"
    py -3 "tools/campo/equipo.py" "$v/state/save.bin"
}
