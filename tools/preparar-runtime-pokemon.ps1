# Prepara localmente la carpeta del runtime Pokémon que el launcher busca junto a su exe: pokemon\gen5\.
# Solo herramientas publicables: gen5.exe (MIT o Apache-2.0) con sus licencias y, opcionalmente, un MinGW-w64.
# Nunca ROMs, instalaciones, game.dll, C generado ni guardados. No publica nada: subirlo a una release
# requiere autorización del usuario (ver docs/pokemon/bw2/TASKS.md, P-F7-PACK).
# Uso: .\tools\preparar-runtime-pokemon.ps1 -Destino <carpeta del launcher> [-MinGW <raíz de MinGW con bin\gcc.exe>]
param(
    [Parameter(Mandatory)][string]$Destino,
    [string]$Gen5Src = (Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) 'gen5-recomp'),
    [string]$MinGW
)
$ErrorActionPreference = 'Stop'
$exe = Join-Path $Gen5Src 'target\release\gen5.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "Falta $exe. Compila gen5 con cargo build --release --locked." }
$out = Join-Path $Destino 'pokemon\gen5'
New-Item -ItemType Directory -Force -Path $out | Out-Null
Copy-Item -LiteralPath $exe -Destination $out -Force
foreach ($l in 'LICENSE-MIT', 'LICENSE-APACHE') { Copy-Item -LiteralPath (Join-Path $Gen5Src $l) -Destination $out -Force }
$sha = (git -C $Gen5Src rev-parse HEAD).Trim()
$dirty = (git -C $Gen5Src status --porcelain)
$version = (& $exe version --json | ConvertFrom-Json).version
@(
    "gen5 $version",
    "origen https://github.com/danicenador/gen5-recomp $sha$(if ($dirty) { ' (con cambios locales)' })",
    "sha256 $((Get-FileHash -Algorithm SHA256 -LiteralPath $exe).Hash.ToLower())",
    'El runtime no incluye ningún juego: cada jugador genera su instalación desde la copia de su cartucho.'
) | Set-Content -LiteralPath (Join-Path $out 'VERSION.txt') -Encoding utf8
if ($MinGW) {
    if (-not (Test-Path -LiteralPath (Join-Path $MinGW 'bin\gcc.exe'))) { throw "No hay bin\gcc.exe en $MinGW" }
    robocopy $MinGW (Join-Path $out 'mingw') /E /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy falló ($LASTEXITCODE)" }
}
# Auditoría: ningún dato derivado de una ROM en la carpeta.
$prohibidos = Get-ChildItem -LiteralPath $out -Recurse -File | Where-Object {
    $_.Extension -in '.nds', '.bin', '.sav' -or $_.Name -in 'game.dll', 'manifest.json', 'build.json', 'pc-settings.json'
}
if ($prohibidos) { throw "Archivos no publicables en el runtime: $($prohibidos.FullName -join ', ')" }
Write-Host "Runtime Pokémon preparado en $out ($version)"
