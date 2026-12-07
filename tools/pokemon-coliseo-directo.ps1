[CmdletBinding(DefaultParameterSetName='Host')]
param(
    [Parameter(Mandatory)][string]$Gen5,
    [Parameter(Mandatory)][string]$Cache,
    [Parameter(Mandatory)][string]$Partida,
    [Parameter(ParameterSetName='Host', Mandatory)][switch]$Anfitrion,
    [Parameter(ParameterSetName='Host')][ValidateRange(1,65535)][int]$Puerto = 47631,
    [Parameter(ParameterSetName='Guest', Mandatory)][string]$Unirse,
    [switch]$Dobles
)

$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath $Gen5).ProviderPath
$cacheDir = (Resolve-Path -LiteralPath $Cache).ProviderPath
$estado = (Resolve-Path -LiteralPath $Partida).ProviderPath
if (-not (Test-Path -LiteralPath (Join-Path $estado 'save.bin') -PathType Leaf)) {
    throw 'La partida seleccionada no contiene save.bin.'
}
$version = & $exe version --json | ConvertFrom-Json
if ($LASTEXITCODE -ne 0 -or -not $version.directColiseum) {
    throw 'Esta versión de Gen5 no admite la conexión directa del Coliseo.'
}
$instalacion = Get-Content -LiteralPath (Join-Path $cacheDir 'manifest.json') -Raw | ConvertFrom-Json
if ($instalacion.game_code -notin 'IRES','IRDS') {
    throw 'El Coliseo directo admite las ediciones españolas de Blanco 2 y Negro 2.'
}

function Obtener-Archivo([string]$Ruta, [string]$Huella) {
    if (-not (Test-Path -LiteralPath $Ruta -PathType Leaf)) {
        if ($Huella) { throw "Falta el archivo de la Randomlocke: $Ruta" }
        return $null
    }
    if ($Huella -and (Get-FileHash -LiteralPath $Ruta -Algorithm SHA256).Hash -ne $Huella) {
        throw "El archivo de la Randomlocke no coincide con su manifiesto: $Ruta"
    }
    (Resolve-Path -LiteralPath $Ruta).ProviderPath
}

$variables = [ordered]@{
    GEN5_STATE_DIR = $estado
    GEN5_ROM_PATCH = $null
    GEN5_SPECIES_LIMIT = $null
    GEN5_FAIRY = $null
    GEN5_ITEMS = $null
    GEN5_ABILITY_MAP = $null
    GEN5_ICON_PALETTES = $null
}
$random = Join-Path $estado 'random'
if (Test-Path -LiteralPath $random) {
    $partidaRandom = Get-Content -LiteralPath (Join-Path $random 'run.json') -Raw | ConvertFrom-Json
    if ($partidaRandom.kind -ne 'wii-launcher.pokemon.randomrun' -or
        $partidaRandom.edition -ne $instalacion.game -or
        $partidaRandom.gameCode -cne $instalacion.game_code -or
        ($partidaRandom.romCrc32 -and $partidaRandom.romCrc32 -ne $instalacion.rom_crc32) -or
        $partidaRandom.patchSha256 -notmatch '^[0-9a-f]{64}$') {
        throw 'El manifiesto de esta Randomlocke no corresponde a la instalación.'
    }
    if ($partidaRandom.minimumExpansion -gt $version.expansion) {
        throw 'La Randomlocke requiere una capacidad de expansión más reciente.'
    }
    $variables.GEN5_ROM_PATCH = Obtener-Archivo (Join-Path $random 'run.g5rp') $partidaRandom.patchSha256
    $variables.GEN5_ITEMS = Obtener-Archivo (Join-Path $random 'objetos.bin') $partidaRandom.itemsSha256
    $variables.GEN5_ABILITY_MAP = Obtener-Archivo (Join-Path $random 'habilidades.bin') $partidaRandom.abilitiesSha256
    $variables.GEN5_ICON_PALETTES = Obtener-Archivo (Join-Path $random 'iconos.bin') $partidaRandom.palettesSha256
    if ($partidaRandom.speciesLimit -gt 649) {
        $variables.GEN5_SPECIES_LIMIT = [string]$partidaRandom.speciesLimit
    }
    if ($partidaRandom.fairy) {
        $variables.GEN5_FAIRY = [string][int]$partidaRandom.fairy
    }
}

$opciones = @('run', $cacheDir, '--continue')
if ($Anfitrion) { $opciones += "--coliseo-host=$Puerto" }
else { $opciones += "--coliseo-join=$Unirse" }
if ($Dobles) { $opciones += '--coliseo-doubles' }

$anteriores = @{}
try {
    foreach ($nombre in $variables.Keys) {
        $anteriores[$nombre] = [Environment]::GetEnvironmentVariable($nombre)
        [Environment]::SetEnvironmentVariable($nombre, $variables[$nombre])
    }
    & $exe @opciones
    $codigo = $LASTEXITCODE
} finally {
    foreach ($nombre in $anteriores.Keys) {
        [Environment]::SetEnvironmentVariable($nombre, $anteriores[$nombre])
    }
}
exit $codigo
