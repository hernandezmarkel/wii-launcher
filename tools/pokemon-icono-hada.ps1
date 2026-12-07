# Descarga el icono de tipo Hada de estilo Gen 5 del repositorio smogon/sprites (commit fijado) y lo convierte a
# índices de 32x16 (un byte por píxel) para la paleta 1 de los iconos de tipo del juego: 15 blanco, 14 gris,
# 13 relleno (color nuevo) y 2 borde. Queda solo en este equipo (%LOCALAPPDATA%\Gen5Toolchain\expansion\ui).
# Créditos: docs/pokemon/bw2/CREDITOS_SPRITES.md.
param([string]$Commit = '685f60c81d955d056fc018e51292fa069cddbb19')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$dir = Join-Path $env:LOCALAPPDATA 'Gen5Toolchain\expansion\ui'
New-Item -ItemType Directory -Force -Path $dir | Out-Null
$png = Join-Path $dir 'Fairy.png'
if (-not (Test-Path -LiteralPath $png)) {
    Invoke-WebRequest -UseBasicParsing "https://raw.githubusercontent.com/smogon/sprites/$Commit/src/_uncategorized/noncanonical/ui/types/gen5/Fairy.png" -OutFile $png
}
$image = [Drawing.Bitmap]::FromFile($png)
try {
    if ($image.Width -ne 32 -or $image.Height -gt 16) { throw "Fairy.png mide $($image.Width)x$($image.Height); se esperaba 32 de ancho y 16 de alto como mucho" }
    $top = [int][math]::Floor((16 - $image.Height) / 2)
    $out = New-Object 'byte[]' 512
    for ($y = 0; $y -lt $image.Height; $y++) {
        for ($x = 0; $x -lt 32; $x++) {
            $c = $image.GetPixel($x, $y)
            $brightness = ($c.R + $c.G + $c.B) / 3
            $index = if ($c.A -lt 128) { 0 }
                     elseif ($brightness -ge 230) { 15 }                       # texto blanco
                     elseif ([math]::Abs($c.R - $c.G) -lt 24 -and [math]::Abs($c.G - $c.B) -lt 24) { 14 }  # gris
                     elseif ($brightness -ge 140) { 13 }                       # relleno rosa
                     else { 2 }                                                # borde
            $out[($y + $top) * 32 + $x] = [byte]$index
        }
    }
    [IO.File]::WriteAllBytes((Join-Path $dir 'hada.idx'), $out)
    # Color de relleno (BGR555) para el hueco 13 de la paleta 1.
    $fill = $null
    for ($y = 0; $y -lt $image.Height -and -not $fill; $y++) { for ($x = 0; $x -lt 32; $x++) { if ($out[($y + $top) * 32 + $x] -eq 13) { $fill = $image.GetPixel($x, $y); break } } }
    # [int]: con bytes, -shl desborda y el color salía rojo.
    $bgr = ([int]$fill.R -shr 3) -bor (([int]$fill.G -shr 3) -shl 5) -bor (([int]$fill.B -shr 3) -shl 10)
    [IO.File]::WriteAllBytes((Join-Path $dir 'hada.pal'), [BitConverter]::GetBytes([uint16]$bgr))
    Write-Host "Icono de Hada listo en $dir"
} finally { $image.Dispose() }
