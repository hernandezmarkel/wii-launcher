# Genera un parche animado local a partir de una expansión ya preparada.
param(
    [Parameter(Mandatory)][string]$Rom,
    [Parameter(Mandatory)][string]$Expansion,
    [Parameter(Mandatory)][string]$BoundlessRom,
    [Parameter(Mandatory)][string]$Output,
    [switch]$IncluirGritos,
    [string]$PokeApi = (Join-Path $env:LOCALAPPDATA 'Gen5Toolchain/expansion/fuentes/pokeapi-de6760be38b60a3024f1d9054330ff265f0dc619'),
    [string]$Tool = (Get-ChildItem (Join-Path $PSScriptRoot '../build-pokemon') -Recurse -Filter 'wl_pokemon_rand.exe' |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName)
)
$ErrorActionPreference = 'Stop'
$Rom = (Resolve-Path -LiteralPath $Rom).Path
$Expansion = (Resolve-Path -LiteralPath $Expansion).Path
$BoundlessRom = (Resolve-Path -LiteralPath $BoundlessRom).Path
$Output = [IO.Path]::GetFullPath($Output)
if ([IO.Path]::GetExtension($Output) -ne '.g5rp' -or (Test-Path -LiteralPath $Output)) {
    throw 'Indica una ruta nueva con extensión .g5rp.'
}
$suffixes = '.habilidades', '.objetos', '.paletas', '.txt'
foreach ($suffix in $suffixes) {
    if (Test-Path -LiteralPath "$Output$suffix") {
        throw "Ya existe $Output$suffix."
    }
}
$analysis = Join-Path (Split-Path -Parent $Output) ((Split-Path -Leaf $Output) + '.boundless-local')
New-Item -ItemType Directory -Force -Path $analysis | Out-Null
$oldPatch = $env:WL_BASE_PATCH
try {
    $env:WL_BASE_PATCH = $null
    & $Tool nitro-inventory $BoundlessRom | Set-Content -LiteralPath (Join-Path $analysis 'inventario-nitro.jsonl') -Encoding utf8
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo inventariar la ROM de Boundless.' }
    & $Tool narc-text $BoundlessRom 'a/0/0/2' 90 | Set-Content -LiteralPath (Join-Path $analysis 'nombres-90.jsonl') -Encoding utf8
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo leer el banco de nombres de Boundless.' }
    $env:WL_BASE_PATCH = $Expansion
    $personal = Join-Path $analysis 'personal-destino.jsonl'
    & $Tool nitro-inventory $Rom 'a/0/1/6' | Set-Content -LiteralPath $personal -Encoding utf8
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo leer el catálogo de formas de destino.' }
    & py -X utf8 (Join-Path $PSScriptRoot 'pokemon-mapear-boundless.py') $analysis $PokeApi --rom $BoundlessRom --destino-personal $personal
    if ($LASTEXITCODE -ne 0) { throw 'No se pudieron resolver las identidades de Boundless.' }
    $options = @()
    if ($IncluirGritos) { $options += '--gritos' }
    & $Tool boundless-sprite-overlay $Rom $BoundlessRom (Join-Path $analysis 'inventario-sprites.jsonl') $Output @options
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo preparar el parche animado.' }
    foreach ($suffix in $suffixes) {
        if (Test-Path -LiteralPath "$Expansion$suffix") {
            Copy-Item -LiteralPath "$Expansion$suffix" -Destination "$Output$suffix"
        }
    }
} finally {
    $env:WL_BASE_PATCH = $oldPatch
}
