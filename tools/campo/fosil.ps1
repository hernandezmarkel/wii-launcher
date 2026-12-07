# Restauración de fósiles en campo, en las dos ediciones (solo QA). Parte del estado de la bola 7001 de la Ruta 19: pone
# los objetos -Objetos en la bolsa (bolsa-poner.py) y convierte la bola en la investigadora del Museo de Ciudad Gres
# (actor-qa.py: guion 10280, actor 6). Habla con ella, dice «Sí», baja -Primero huecos en la lista de fósiles y
# -Segundo en la de mitades de abajo (-1: sin esa lista), pasa los mensajes con A hasta el fotograma -UltimaA y después
# con B hasta -FotoB (B también dice «No» al mote), y guarda. Muestra el equipo y lo que queda en la bolsa de cada objeto.
param([Parameter(Mandatory)][string]$Paquete, [string]$Objetos='', [Parameter(Mandatory)][string]$Nombre,
      [int]$Primero=-1, [int]$Segundo=-1, [int]$UltimaA=3810, [int]$FotoB=4000, [string]$Gen5='gen5-chapa.exe',
      [string]$CacheDir='cache-mochila', [int]$Equipo=0, [string]$Desde='')
$ErrorActionPreference='Stop'
$q='build-pokemon/qa-auditoria-combate'
$c="$q/campo"
$items=@($Objetos -split ' ' | ? { $_ })
foreach ($ed in 'pokemon-black-2','pokemon-white-2') {
    $estado="$c/estados/$ed-fosil-$Nombre"
    New-Item -ItemType Directory -Force $estado | Out-Null
    Copy-Item "$c/estados/$ed-bola7001/firmware.bin" $estado -Force
    $tmp="$estado/bolsa.bin"
    $origen=if ($Desde) { "$((Get-ChildItem "$c/runs" -Directory -Filter "*-fosil-$Desde-$ed" | Sort-Object Name | Select-Object -Last 1).FullName)/state/save.bin" } else { "$c/estados/$ed-bola7001/save.bin" }
    if ($Objetos) { py -3 tools/campo/bolsa-poner.py $origen $tmp @items | Out-Null } else { Copy-Item $origen $tmp }
    if ($Equipo) { py -3 tools/campo/equipo-qa.py $tmp $tmp $Equipo | Out-Null }
    if ($Desde) { Copy-Item $tmp "$estado/save.bin" } else { py -3 tools/campo/actor-qa.py $tmp "$estado/save.bin" 7001 10280 6 | Out-Null }
    Remove-Item $tmp
    $in=@('1300-1305:start','1500-1506:start') + (0..7 | % { $f=1650+$_*120; "$f-$($f+5):a" })
    if ($Primero -ge 0) { $in += @(0..$Primero | ? { $_ -lt $Primero } | % { $f=2700+$_*100; "$f-$($f+5):down" }) + @('2900-2905:a') }
    if ($Segundo -ge 0) { $in += @(0..$Segundo | ? { $_ -lt $Segundo } | % { $f=3050+$_*50; "$f-$($f+5):down" }) + @('3200-3205:a') }
    $desde=if ($Primero -ge 0) { 3400 } else { 2610 }
    for ($f=$desde; $f -le $UltimaA; $f+=120) { $in += "$f-$($f+5):a" }
    for ($f=$UltimaA+120; $f -le $FotoB; $f+=120) { $in += "$f-$($f+5):b" }
    $in += @("$($FotoB+800)-$($FotoB+808):x", "$($FotoB+2000)-$($FotoB+2008):a",
             "$($FotoB+2600)-$($FotoB+2608):a", "$($FotoB+3200)-$($FotoB+3208):a")
    $inputs="$c/fosil-$Nombre-$ed.inputs"
    $in | Set-Content $inputs
    $tc="$c/fosil-$Nombre.touches"
    "$($FotoB+1400)-$($FotoB+1407):60:142" | Set-Content $tc
    & tools/campo/correr.ps1 -Name "fosil-$Nombre-$ed" -State $estado -Patch "$q/$Paquete/$ed/paquete/expansion.g5rp" -Inputs $inputs -Touches $tc -Frames ($FotoB+4000) -Ed $ed -Every 250 -Gen5 $Gen5 -CacheDir $CacheDir *> $null
    $r=(Get-ChildItem "$c/runs" -Directory -Filter "*-fosil-$Nombre-$ed" | Sort-Object Name | Select-Object -Last 1).FullName
    "$ed $((Get-Content "$r/summary.json" -Raw | ConvertFrom-Json).result) $r"
    py -3 tools/campo/equipo.py "$r/state/save.bin"
    foreach ($i in $items) { "$($i.Split('=')[0]): $(py -3 tools/campo/bolsa.py "$r/state/save.bin" $i.Split('=')[0])" }
}
