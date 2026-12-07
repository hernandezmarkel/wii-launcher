# Descarga los sprites de estilo Blanco/Negro de PokeAPI/sprites (commit fijado) para las especies de la
# expansión y los convierte a G5SP con pokemon-sprite-indices.ps1. Los archivos quedan solo en este equipo,
# en %LOCALAPPDATA%\Gen5Toolchain\expansion\sprites\<commit>; ni los PNG ni los G5SP van a Git.
# Créditos de los sprites (proyecto de Smogon): docs/pokemon/bw2/CREDITOS_SPRITES.md
param(
    [int]$First = 650,
    [int]$Last = 1025,
    [string]$Commit = 'c0542f7c51215d9672439012838c99f520596cbd',
    # Ids de PokeAPI de formas (megas: 10033 en adelante) que se añaden a las especies.
    [int[]]$Ids = @()
)
$ErrorActionPreference = 'Stop'
$dir = Join-Path $env:LOCALAPPDATA "Gen5Toolchain\expansion\sprites\$Commit"
New-Item -ItemType Directory -Force -Path $dir | Out-Null
$base = "https://raw.githubusercontent.com/PokeAPI/sprites/$Commit/sprites/pokemon/versions/generation-v/black-white"
$variants = @(@('', ''), @('back/', 'back-'), @('shiny/', 'shiny-'), @('back/shiny/', 'back-shiny-'))
$missing = 0
$range = if ($Last -ge $First) { @($First..$Last) } else { @() }
foreach ($n in ($range + $Ids)) {
    foreach ($v in $variants) {
        $file = Join-Path $dir "$($v[1])$n.png"
        if (Test-Path -LiteralPath $file) { continue }
        try { Invoke-WebRequest -UseBasicParsing -Uri "$base/$($v[0])$n.png" -OutFile $file }
        catch { $missing++; Write-Host "no existe $($v[0])$n.png" }
    }
    $g5sp = Join-Path $dir "$n.g5sp"
    if ((Test-Path -LiteralPath (Join-Path $dir "$n.png")) -and -not (Test-Path -LiteralPath $g5sp)) {
        try { & (Join-Path $PSScriptRoot 'pokemon-sprite-indices.ps1') -Folder $dir -Number $n -Out $g5sp | Out-Null } catch { Write-Host "error en ${n}: $_" }
    }
}
$count = (Get-ChildItem -LiteralPath $dir -Filter '*.g5sp').Count
Write-Host "G5SP: $count en $dir (archivos que no existen en el origen: $missing)"
