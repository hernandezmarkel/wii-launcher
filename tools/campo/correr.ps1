param([Parameter(Mandatory)][string]$Name, [Parameter(Mandatory)][string]$State, [Parameter(Mandatory)][string]$Patch,
      [Parameter(Mandatory)][string]$Inputs, [string]$Touches, [int]$Frames=8000, [string]$Ed='pokemon-black-2',
      [string]$Gen5='gen5-fase2.exe', [int]$Every=150, [string]$CacheDir='cache-fase2', [int]$Seconds=300)
# Replay de campo sobre una copia del estado, con un paquete G5RP concreto. Uso desde la raíz del repo.
$ErrorActionPreference='Stop'
$q='build-pokemon/qa-auditoria-combate'
$cache=Get-ChildItem "$q/$CacheDir/$Ed" -Directory | Select-Object -First 1
$p=(Resolve-Path $Patch).Path
$env:GEN5_ROM_PATCH=$p
$env:GEN5_ITEMS="$p.objetos"
$env:GEN5_ABILITY_MAP="$p.habilidades"
$env:GEN5_ICON_PALETTES="$p.paletas"
$env:GEN5_SPECIES_LIMIT='1131'
$env:GEN5_FAIRY='572'
$args2=@{Cache=$cache.FullName; Inputs=$Inputs; Frames=$Frames; Seconds=$Seconds; State=$State; Name=$Name; Out="$q/campo/runs"; Gen5="$q/$Gen5"; ScreenshotEvery=$Every}
if ($Touches) { $args2.Touches=$Touches }
& ./tools/pokemon-smoke.ps1 @args2
