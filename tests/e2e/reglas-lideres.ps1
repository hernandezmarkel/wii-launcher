# Prueba con datos reales: genera varias semillas con «Dificultad por medallas» sobre Negra 2 + expansión Boundless y
# comprueba en los ocho líderes (y revanchas): sin tipo temático, evolución completa desde el nivel 36 y una megapiedra.
# Uso: reglas-lideres.ps1 -Tool wl_pokemon_rand.exe -Rom negra2.nds -Expansion expansion.g5rp -Config config.json
param([Parameter(Mandatory)][string]$Tool, [Parameter(Mandatory)][string]$Rom, [Parameter(Mandatory)][string]$Expansion,
      [Parameter(Mandatory)][string]$Config, [string[]]$Seeds = @('alfa', 'beta', 'gamma'))
$ErrorActionPreference = 'Stop'
$out = Join-Path ([IO.Path]::GetTempPath()) ('lideres-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $out | Out-Null
$env:WL_RAND_EXPANSION = '1'; $env:WL_BASE_PATCH = $Expansion
foreach ($seed in $Seeds) {
    & $Tool generate $Rom pokemon-black-2 $seed classic "$out\$seed.g5rp" $Config | Out-Null
    if ($LASTEXITCODE) { throw "generate falló ($seed)" }
    Remove-Item Env:WL_BASE_PATCH
    & $Tool leader-rules $Rom "$out\$seed.g5rp" "$Expansion.objetos"
    if ($LASTEXITCODE) { throw "reglas de líderes incumplidas ($seed)" }
    $env:WL_BASE_PATCH = $Expansion
}
Remove-Item -Recurse -Force $out
Write-Output 'OK reglas de líderes'
