# Baya Lupu desde la bolsa, en las dos ediciones: PP llenos (sin efecto), cancelar y uso válido, con guardado.
# Necesita las ejecuciones previas de recogida (recogida-<ed>-662) y de terminar.ps1 (terminar-b2/w2).
$ErrorActionPreference='Stop'
$c='build-pokemon/qa-auditoria-combate/campo'
$base=(Get-Content tools/campo/bolsa.inputs) + @('6000-6004:down','6200-6205:a','6400-6405:a','6700-6705:a')
$cola=@('7600-7605:b','7900-7905:b','8200-8205:b','8500-8505:b','8800-8808:x','10000-10008:a','10600-10608:a','11200-11208:a')
$touch=(Get-Content tools/campo/bolsa-bayas.touches) + @('9400-9407:60:142')
$tf="$c/lupu.touches"; $touch | Set-Content $tf
$casos=@{'llenos'=@('7000-7005:a','7300-7305:a'); 'cancelar'=@('7000-7005:b'); 'valido'=@('7000-7004:down','7150-7155:a','7450-7455:a')}
foreach ($e in @(@('b2','pokemon-black-2'),@('w2','pokemon-white-2'))) {
    $ed=$e[1]
    $pq="$c/paquetes/$ed-662/expansion.g5rp"
    $recogida=(Get-ChildItem "$c/runs" -Directory -Filter "*-recogida-$ed-662" | Sort-Object Name | Select-Object -Last 1).FullName
    $terminar=(Get-ChildItem "$c/runs" -Directory -Filter "*-terminar-$($e[0])" | Sort-Object Name | Select-Object -Last 1).FullName
    $gastado="$c/estados/$ed-lupu-pp-gastados"
    New-Item -ItemType Directory -Force $gastado | Out-Null
    Copy-Item "$terminar/state/firmware.bin" $gastado
    py -3 tools/campo/meter.py "$terminar/state/save.bin" "$gastado/save.bin" 662 1 bayas | Out-Null
    foreach ($k in 'llenos','cancelar','valido') {
        $state = if ($k -eq 'valido') { $gastado } else { "$recogida/state" }
        $in="$c/lupu-$k.inputs"; ($base + $casos[$k] + $cola) | Set-Content $in
        & tools/campo/correr.ps1 -Name "lupu-$k-$($e[0])" -State $state -Patch $pq -Inputs $in -Touches $tf -Frames 12000 -Ed $ed -Every 150 *> $null
        $v=(Get-ChildItem "$c/runs" -Directory -Filter "*-lupu-$k-$($e[0])" | Sort-Object Name | Select-Object -Last 1).FullName
        $s=Get-Content "$v/summary.json" -Raw | ConvertFrom-Json
        "$($e[0]) $k $($s.result) guardado=$($s.save_changed) | antes: $(py -3 tools/campo/bolsa.py "$state/save.bin" 662) $((py -3 tools/campo/equipo.py "$state/save.bin")[0])"
        "      después: $(py -3 tools/campo/bolsa.py "$v/state/save.bin" 662) | $(py -3 tools/campo/equipo.py "$v/state/save.bin")"
    }
}
