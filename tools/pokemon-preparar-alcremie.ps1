# Convert the numbered Alcremie sprites from the user's local copy of Añil.
param(
    [Parameter(Mandatory)][string]$Graphics,
    [Parameter(Mandatory)][string]$Out,
    [string]$Python = 'python'
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$graphicsRoot = (Resolve-Path -LiteralPath $Graphics).ProviderPath
$source = Join-Path $graphicsRoot 'Pokemon'
$sweets = [ordered]@{
    'strawberry-sweet' = 'STRAWBERRYSWEET'
    'love-sweet' = 'LOVESWEET'
    'flower-sweet' = 'FLOWERSWEET'
    'star-sweet' = 'STARSWEET'
    'clover-sweet' = 'CLOVERSWEET'
    'berry-sweet' = 'BERRYSWEET'
    'ribbon-sweet' = 'RIBBONSWEET'
}
$folders = [ordered]@{
    'Front' = ''
    'Back' = 'back-'
    'Front shiny' = 'shiny-'
    'Back shiny' = 'back-shiny-'
}

# Añil's numbered resources match its species table. Index 63 in the local reference is Mega Alcremie.
foreach ($form in 1..62) {
    foreach ($folder in $folders.Keys) {
        $asset = Join-Path $source "$folder/ALCREMIE_$form.png"
        if (-not (Test-Path -LiteralPath $asset -PathType Leaf)) {
            throw "Falta el recurso $asset"
        }
    }
}

New-Item -ItemType Directory -Force -Path $Out | Out-Null
$destination = (Resolve-Path -LiteralPath $Out).ProviderPath
$stage = Join-Path $destination ("entradas-alcremie-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stage | Out-Null
$inputs = @($folders.Values | ForEach-Object { Join-Path $stage "${_}869.png" })
try {
    foreach ($form in 1..62) {
        foreach ($folder in $folders.Keys) {
            $asset = Join-Path $source "$folder/ALCREMIE_$form.png"
            $input = Join-Path $stage ($folders[$folder] + '869.png')
            $sheet = [Drawing.Bitmap]::new($asset)
            try {
                # In Añil each frame occupies a square whose side is the sheet height.
                if ($sheet.Width % $sheet.Height -ne 0) { throw "Tira de fotogramas incompatible: $asset" }
                $size = $sheet.Height
                $frame = $sheet.Clone([Drawing.Rectangle]::new(0, 0, $size, $size),
                    [Drawing.Imaging.PixelFormat]::Format32bppArgb)
                try { $frame.Save($input, [Drawing.Imaging.ImageFormat]::Png) }
                finally { $frame.Dispose() }
            } finally { $sheet.Dispose() }
        }
        & (Join-Path $PSScriptRoot 'pokemon-sprite-indices.ps1') -Folder $stage -Number 869 -Out (Join-Path $destination "$form.g5sp")
    }
} finally {
    foreach ($input in $inputs) {
        if (Test-Path -LiteralPath $input) { Remove-Item -LiteralPath $input }
    }
    Remove-Item -LiteralPath $stage
}

$icons = Join-Path $destination 'iconos'
New-Item -ItemType Directory -Force -Path $icons | Out-Null
foreach ($sweet in $sweets.Keys) {
    $sourceIcon = Join-Path $graphicsRoot ("Items/" + $sweets[$sweet] + ".png")
    $targetIcon = Join-Path $icons "$sweet.4bpp"
    if (Test-Path -LiteralPath $targetIcon) { Remove-Item -LiteralPath $targetIcon }
    & $Python (Join-Path $PSScriptRoot 'pokemon-icono-4bpp.py') $sourceIcon $targetIcon
    if ($LASTEXITCODE -ne 0) { throw "No se pudo convertir el icono $sweet." }
}
