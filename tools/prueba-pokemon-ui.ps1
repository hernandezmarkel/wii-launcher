# Capturas reproducibles del launcher. Usa el vídeo dummy y un perfil temporal por proceso.
param(
    [string]$Build = 'build-pokemon',
    [string]$DevBuild = 'build-pokemon-dev',
    [string]$Output = 'build-pokemon/qa'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$normal = Join-Path $root "$Build/wii-launcher.exe"
$dev = Join-Path $root "$DevBuild/wii-launcher.exe"
$dest = (New-Item -ItemType Directory -Path (Join-Path $root $Output) -Force).FullName
$session = (New-Item -ItemType Directory -Path (Join-Path $dest ([guid]::NewGuid()))).FullName
if (!(Test-Path $normal) -or !(Test-Path $dev)) {
    throw 'Compila la variante normal y la variante WL_POKEMON_DEV=ON antes del smoke de UI.'
}
Add-Type -AssemblyName System.Drawing
$keys = @('SDL_VIDEO_DRIVER', 'SDL_RENDER_DRIVER', 'WL_LOCALAPPDATA', 'WL_APPDATA', 'WL_SCALE', 'WL_POKEMON_QA_MIN_WINDOW')
$original = @{}
foreach ($key in $keys) { $original[$key] = [Environment]::GetEnvironmentVariable($key, 'Process') }
$cases = @(
    @{Name='inicio'; Exe=$normal; Args='--pokemon'; Scale='1'}
    @{Name='biblioteca'; Exe=$dev; Args='--pokemon-preview library'; Scale='1.25'}
    @{Name='ficha'; Exe=$dev; Args='--pokemon-preview edition'; Scale='1.5'}
    @{Name='pantallas'; Exe=$dev; Args='--pokemon-preview ds'; Scale='1'}
    @{Name='randomlocke'; Exe=$dev; Args='--pokemon-preview random'; Scale='1'}
    @{Name='random-avanzado'; Exe=$dev; Args='--pokemon-preview random-advanced'; Scale='1.25'}
    @{Name='dualocke-reglas'; Exe=$dev; Args='--pokemon-preview dual-rules'; Scale='1'}
    @{Name='dualocke-ventana-minima'; Exe=$dev; Args='--pokemon-preview dual-rules'; Scale='1'; Min=$true}
    @{Name='dualocke-progreso'; Exe=$dev; Args='--pokemon-preview dual-session'; Scale='1'}
    @{Name='combate'; Exe=$dev; Args='--pokemon-preview pvp'; Scale='1'}
    @{Name='perfil'; Exe=$dev; Args='--pokemon-preview profile'; Scale='1'}
    @{Name='conflicto'; Exe=$dev; Args='--pokemon-preview conflict'; Scale='1'}
    @{Name='wii'; Exe=$normal; Args=''; Scale='1'}
    @{Name='cuenta'; Exe=$normal; Args='--account'; Scale='1'}
    @{Name='mods'; Exe=$normal; Args='--mods --select 0'; Scale='1'}
)
try {
    $env:SDL_VIDEO_DRIVER = 'dummy'
    $env:SDL_RENDER_DRIVER = 'software'
    foreach ($case in $cases) {
        $env:WL_SCALE = $case.Scale
        $env:WL_POKEMON_QA_MIN_WINDOW = if ($case.Min) { '1' } else { $null }
        $env:WL_LOCALAPPDATA = Join-Path $session "$($case.Name)-local"
        $env:WL_APPDATA = Join-Path $session "$($case.Name)-roaming"
        $bmp = Join-Path $session "$($case.Name).bmp"
        $arguments = $case.Args + ' --screenshot "' + $bmp + '"'
        $process = Start-Process -FilePath $case.Exe -ArgumentList $arguments.Trim() -WindowStyle Hidden -PassThru
        if (!$process.WaitForExit(15000)) {
            $process.Kill()
            throw "Timeout en $($case.Name)"
        }
        if ($process.ExitCode -ne 0 -or !(Test-Path $bmp)) {
            throw "Falló $($case.Name) con exit $($process.ExitCode)"
        }
        $image = [Drawing.Image]::FromFile($bmp)
        try {
            $png = [IO.Path]::ChangeExtension($bmp, 'png')
            $image.Save($png, [Drawing.Imaging.ImageFormat]::Png)
            Write-Output "$($case.Name) $($image.Width)x$($image.Height) $png"
        } finally {
            $image.Dispose()
        }
    }
} finally {
    foreach ($key in $keys) { [Environment]::SetEnvironmentVariable($key, $original[$key], 'Process') }
}
