# Prepara la expansión Gen IX de Blanco 2 / Negro 2 para el launcher: descarga las fuentes fijadas (datos de
# Showdown, CSV de PokeAPI y sprites), convierte los sprites y genera el parche en la carpeta que lee el
# launcher (%LOCALAPPDATA%\WiiLauncher\pokemon\cache\expansion\<edición>\expansion.g5rp). Todo queda en este
# equipo; nada va a Git ni a ningún servidor. Créditos de los sprites: docs/pokemon/bw2/CREDITOS_SPRITES.md.
# Uso: .\tools\pokemon-preparar-expansion.ps1 -Rom <ROM de Blanco 2 o Negro 2> -Edition pokemon-white-2|pokemon-black-2
param(
    [Parameter(Mandatory)][string]$Rom,
    [Parameter(Mandatory)][ValidateSet('pokemon-white-2', 'pokemon-black-2')][string]$Edition,
    # Opcional: copia local de Boundless Black 2 v1.0.4 para animar especies y formas y añadir sus gritos.
    [string]$BoundlessRom,
    # Opcional: otra carpeta de salida (QA); por defecto, la caché que lee el launcher.
    [string]$OutDir,
    # Opcional: preparar solo la ampliación de objetos sobre un parche ya verificado.
    [string]$MigrarObjetosDesde,
    # Candidato de la misma edición que aporta los objetos nuevos.
    [string]$CandidatoObjetos,
    # La compilación más reciente de la herramienta (la carpeta de salida depende de la configuración de CMake).
    [string]$Tool = (Get-ChildItem (Join-Path $PSScriptRoot '..\build-pokemon') -Recurse -Filter 'wl_pokemon_rand.exe' |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName)
)
$ErrorActionPreference = 'Stop'
$root = Join-Path $env:LOCALAPPDATA 'Gen5Toolchain\expansion'
if ($MigrarObjetosDesde -or $CandidatoObjetos) {
    if (-not $MigrarObjetosDesde -or -not $CandidatoObjetos) {
        throw 'Indica el parche existente con -MigrarObjetosDesde y el G5IT v4 preparado con -CandidatoObjetos.'
    }
    $out = if ($OutDir) { $OutDir } else { Join-Path $root "qa\migraciones\$Edition\$([Guid]::NewGuid().ToString('N'))" }
    $out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($out)
    if (Test-Path -LiteralPath $out) { throw 'El destino de la migración ya existe. Usa una ruta nueva.' }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $out) | Out-Null
    & $Tool migrate-items $Rom $MigrarObjetosDesde $CandidatoObjetos $out
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo migrar la expansión.' }
    Write-Output "Expansión de prueba preparada en $out"
    return
}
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
# Magearna Color Vetusto (10147): Boundless no la tiene; su mega (10318) ya entra con las «-mega».
$megaIds += 10147
& (Join-Path $PSScriptRoot 'pokemon-sprites-expansion.ps1') -Ids $megaIds
& (Join-Path $PSScriptRoot 'pokemon-icono-hada.ps1')
$sprites = Join-Path $root 'sprites\c0542f7c51215d9672439012838c99f520596cbd'

$out = if ($OutDir) { $OutDir } else { Join-Path $env:LOCALAPPDATA "WiiLauncher\pokemon\cache\expansion\$Edition" }
New-Item -ItemType Directory -Force -Path $out | Out-Null
if ($BoundlessRom) {
    # Solo la versión cuyo resultado publica magickappy (INVENTARIO_BOUNDLESS.md).
    $expected = '8b97efdba76c707c024127e64f592efa21400c519dc68a172f8d890cf0227c1f'
    $hash = (Get-FileHash -LiteralPath $BoundlessRom -Algorithm SHA256).Hash.ToLower()
    if ($hash -ne $expected) { throw "La ROM de Boundless no es la v1.0.4 compatible ($hash)." }
    # Base sin animar junto al parche final; el parche anterior se sustituye solo si todo sale bien.
    $work = Join-Path $out 'preparacion'
    if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $work | Out-Null
    $base = Join-Path $work 'base.g5rp'
    & $Tool expand $Rom $sources $pokeapi $sprites $base
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo generar la expansión.' }
    $animated = Join-Path $work 'expansion.g5rp'
    # Vínculo en C++ con el manifiesto fijo de identidades (sin Python): resultado idéntico al de
    # pokemon-animar-expansion.ps1, que sigue siendo la herramienta de desarrollo.
    $manifest = Join-Path $PSScriptRoot '..\pokemon\random\data\boundless-v104-identidades.jsonl'
    $itemIcons = Join-Path $PSScriptRoot '..\pokemon\random\data\boundless-v104-iconos.jsonl'
    $oldPatch = $env:WL_BASE_PATCH
    try {
        $env:WL_BASE_PATCH = $base
        & $Tool boundless-sprite-overlay $Rom $BoundlessRom $manifest $animated --gritos --formas "$base.txt" --paletas "$base.paletas" --iconos $itemIcons
        if ($LASTEXITCODE -ne 0) { throw 'No se pudo preparar el parche animado.' }
    } finally {
        $env:WL_BASE_PATCH = $oldPatch
    }
    foreach ($suffix in '', '.habilidades', '.objetos', '.paletas', '.txt') {
        $from = if ($suffix -and -not (Test-Path -LiteralPath "$animated$suffix")) { "$base$suffix" } else { "$animated$suffix" }
        if (Test-Path -LiteralPath $from) { Copy-Item -LiteralPath $from -Destination (Join-Path $out "expansion.g5rp$suffix") -Force }
    }
    # Base sin animar junto al parche: el launcher la usa si se vuelve a aplicar Boundless.
    foreach ($suffix in '', '.txt', '.paletas') { Copy-Item -LiteralPath "$base$suffix" -Destination (Join-Path $out "expansion-base.g5rp$suffix") -Force }
    Remove-Item -LiteralPath $work -Recurse -Force
} else {
    # Una base anterior de Boundless dejaría de corresponder al parche nuevo.
    Remove-Item -Path (Join-Path $out 'expansion-base.g5rp*') -ErrorAction SilentlyContinue
    & $Tool expand $Rom $sources $pokeapi $sprites (Join-Path $out 'expansion.g5rp')
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo generar la expansión.' }
}

# El preparador explícito acaba de sustituir la base. La tarjeta puede crear
# una nueva generación sobre ella cuando se vuelva a aplicar Boundless.
$active = Join-Path $out 'boundless.activa'
if (Test-Path -LiteralPath $active -PathType Leaf) { Remove-Item -LiteralPath $active }
$capacity = if ($BoundlessRom) { 105 } else { 20 }
Write-Host "Expansión lista en $out. En el launcher, usa «Preparar expansión Gen IX» en Randomlocke. Los iconos requieren Gen5 con capacidad $capacity."
