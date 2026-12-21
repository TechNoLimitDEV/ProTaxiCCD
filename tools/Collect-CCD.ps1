# Pro Taxi City Car Driving - create a private, local compatibility bundle.
[CmdletBinding()]
param(
    [string] $GameRoot,
    [string] $Destination = [Environment]::GetFolderPath('DesktopDirectory')
)
$ErrorActionPreference = 'Stop'
if (-not $GameRoot) { $GameRoot = Read-Host 'City Car Driving folder (containing bin and data)' }
$GameRoot = $GameRoot.Trim().Trim('"')
if (-not $GameRoot -or -not (Test-Path -LiteralPath $GameRoot -PathType Container)) {
    throw 'Select the City Car Driving installation folder.'
}
if (-not (Test-Path -LiteralPath $Destination -PathType Container)) {
    throw 'Select an existing output folder with -Destination.'
}
$relativePaths = @(
    'data/gui/Common/layouts/WindowPhone.layout'
    'data/config/transportation.ini'
    'data/config/passengers.ini'
)
foreach ($relative in $relativePaths) {
    $filePath = Join-Path $GameRoot $relative
    if (-not (Test-Path -LiteralPath $filePath -PathType Leaf)) {
        throw "Missing file: $filePath"
    }
}
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zipPath = Join-Path $Destination ('CCD-config-' + [guid]::NewGuid().ToString('N') + '.zip')
$zip = [IO.Compression.ZipFile]::Open($zipPath, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($relative in $relativePaths) {
        $filePath = (Get-Item -LiteralPath (Join-Path $GameRoot $relative)).FullName
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $filePath, $relative)
    }
} finally {
    $zip.Dispose()
}
Write-Output "Private ZIP saved to $zipPath"
