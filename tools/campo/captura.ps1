# Captura en la Ruta 19 (solo QA), con los toques y las pulsaciones de la QA de megas: anda por la hierba, abre la
# bolsa de combate, entra en Poké Balls y lanza la primera. Parte de un estado guardado en la Ruta 19 (la QA de megas
# usa el de 20261125-130924-<ed>-guardar-en-ruta19) y de un paquete con los encuentros cambiados (salvajes-qa.py).
# Con GEN5_ITEMS_DEBUG=1, la Ente Ball deja la traza «beast ball <id> species <especie> modifier <fx32>».
param([Parameter(Mandatory)][string]$Nombre, [Parameter(Mandatory)][string]$Estado, [Parameter(Mandatory)][string]$Paquete,
      [Parameter(Mandatory)][string]$Ed, [int]$Frames=24500, [string]$Gen5='gen5-ente.exe', [string]$CacheDir='cache-ente')
$ErrorActionPreference='Stop'
$env:GEN5_ITEMS_DEBUG='1'
$m='build-pokemon/qa-randomizer-relevo/megas-qa'
$corto=@{ 'pokemon-black-2'='b2'; 'pokemon-white-2'='w2' }[$Ed]
& tools/campo/correr.ps1 -Name "captura-$Nombre-$Ed" -State $Estado -Patch $Paquete -Inputs "$m/$corto-captura.inputs" `
    -Touches "$m/captura.touches" -Frames $Frames -Ed $Ed -Every 500 -Gen5 $Gen5 -CacheDir $CacheDir -Seconds 900 *> $null
$r=(Get-ChildItem 'build-pokemon/qa-auditoria-combate/campo/runs' -Directory -Filter "*-captura-$Nombre-$Ed" | Sort-Object Name | Select-Object -Last 1).FullName
"$Ed $Nombre $((Get-Content "$r/summary.json" -Raw | ConvertFrom-Json).result) $r"
Select-String -Path "$r/report.txt" -Pattern 'beast ball' | Select-Object -First 3 | ForEach-Object Line
py -3 tools/campo/equipo.py "$r/state/save.bin"
