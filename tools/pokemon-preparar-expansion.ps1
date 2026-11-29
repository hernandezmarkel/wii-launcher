# Prepara la expansión Gen IX de Blanco 2 / Negro 2 para el launcher: descarga las fuentes fijadas (datos de
# Showdown, CSV de PokeAPI y sprites), convierte los sprites y genera el parche en la carpeta que lee el
# launcher (%LOCALAPPDATA%\WiiLauncher\pokemon\cache\expansion\<edición>\expansion.g5rp). Todo queda en este
# equipo; nada va a Git ni a ningún servidor. Créditos de los sprites: docs/pokemon/bw2/CREDITOS_SPRITES.md.
# Uso: .\tools\pokemon-preparar-expansion.ps1 -Rom <ROM de Blanco 2 o Negro 2> -Edition pokemon-white-2|pokemon-black-2
param(
    [Parameter(Mandatory)][string]$Rom,
    [Parameter(Mandatory)][ValidateSet('pokemon-white-2', 'pokemon-black-2')][string]$Edition,
    # La compilación más reciente de la herramienta (la carpeta de salida depende de la configuración de CMake).
    [string]$Tool = (Get-ChildItem (Join-Path $PSScriptRoot '..\build-pokemon') -Recurse -Filter 'wl_pokemon_rand.exe' |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName)
)
$ErrorActionPreference = 'Stop'
$root = Join-Path $env:LOCALAPPDATA 'Gen5Toolchain\expansion'
$sources = Join-Path $root 'fuentes'
$pokeapiCommit = 'de6760be38b60a3024f1d9054330ff265f0dc619'
$pokeapi = Join-Path $sources "pokeapi-$pokeapiCommit"
New-Item -ItemType Directory -Force -Path $sources, $pokeapi | Out-Null

# Datos de Showdown (MIT) fijados por SHA-256 (ver pokemon/random/FUENTES_CATALOGO.md).
$showdown = @{
    'pokedex.json'   = 'e8fddabe34fb7b2c326893150059e6ec4d0741ea6b021e1b33f3f250abc36876'
    'moves.json'     = '26909a321a7e4528d14a7dffd24173aa03a6845776cf41c39cc3d76f8e14616b'
    'learnsets.json' = 'a7bc6573ddc02ceb27a06aace982e8c2f7b0928c3c31a9911c0ea8926152b484'
    'items.js'       = '02dd05c6f78961de985a4af53cf8b662f6b12b4eb77eeca477f652f0db69d646'
}
foreach ($name in $showdown.Keys) {
    $file = Join-Path $sources $name
    if (-not (Test-Path -LiteralPath $file)) { Invoke-WebRequest -UseBasicParsing "https://play.pokemonshowdown.com/data/$name" -OutFile $file }
    $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLower()
    if ($hash -ne $showdown[$name]) { throw "$name no coincide con la versión fijada ($hash). Bórralo y vuelve a intentarlo, o actualiza la huella tras revisarlo." }
}
# CSV de PokeAPI (BSD-3) del commit fijado.
foreach ($name in 'pokemon_species.csv', 'pokemon.csv', 'pokemon_stats.csv', 'pokemon_species_names.csv',
                  'pokemon_abilities.csv', 'abilities.csv', 'pokemon_types.csv', 'pokemon_egg_groups.csv',
                  'ability_names.csv', 'ability_flavor_text.csv', 'move_names.csv', 'move_flavor_text.csv',
                  'items.csv', 'item_names.csv', 'item_flavor_text.csv') {
    $file = Join-Path $pokeapi $name
    if (-not (Test-Path -LiteralPath $file)) {
        Invoke-WebRequest -UseBasicParsing "https://raw.githubusercontent.com/PokeAPI/pokeapi/$pokeapiCommit/data/v2/csv/$name" -OutFile $file
    }
}
# Sprites (proyecto de Smogon, vía PokeAPI/sprites) convertidos a G5SP.
# Megas: las formas «-mega» de pokemon.csv (ids de PokeAPI).
$megaIds = Import-Csv (Join-Path $pokeapi 'pokemon.csv') | Where-Object { $_.identifier -like '*-mega*' } | ForEach-Object { [int]$_.id }
# Zygarde Completo (10120): la fuente fijada no tiene Mega-Zygarde y su forma Completa es la más parecida.
$megaIds += 10120
# Formas de combate de habilidades (Agrupamiento, Cambio Heroico y Mutapetito): Palafin Heroico y Morpeko Voraz.
$megaIds += 10256, 10187
& (Join-Path $PSScriptRoot 'pokemon-sprites-expansion.ps1') -Ids $megaIds
& (Join-Path $PSScriptRoot 'pokemon-icono-hada.ps1')
$sprites = Join-Path $root 'sprites\c0542f7c51215d9672439012838c99f520596cbd'

$out = Join-Path $env:LOCALAPPDATA "WiiLauncher\pokemon\cache\expansion\$Edition"
New-Item -ItemType Directory -Force -Path $out | Out-Null
& $Tool expand $Rom $sources $pokeapi $sprites (Join-Path $out 'expansion.g5rp')
if ($LASTEXITCODE -ne 0) { throw 'No se pudo generar la expansión.' }
Write-Host "Expansión lista en $out. En el launcher: Randomlocke → «Preparar expansión Gen IX». Los iconos nuevos de megapiedras requieren Gen5 con capacidad 20."
