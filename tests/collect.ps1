# Test only on temporary fixtures, never an actual game installation.
$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ('Pro Taxi ' + [guid]::NewGuid().ToString('N'))
$paths = @('data/gui/Common/layouts/WindowPhone.layout','data/config/transportation.ini','data/config/passengers.ini')
$script = Join-Path $PSScriptRoot '../tools/Collect-CCD.ps1'
foreach ($name in $paths) {
    $file = Join-Path $root $name
    [void][IO.Directory]::CreateDirectory((Split-Path $file))
    [IO.File]::WriteAllText($file, $name)
}
[IO.File]::WriteAllText((Join-Path $root 'unrelated.txt'), 'exclude')
& $script -GameRoot $root -Destination $root
$files = @(Get-ChildItem -LiteralPath $root -Filter '*.zip')
if ($files.Count -ne 1) { throw 'Expected one archive' }
$archive = [IO.Compression.ZipFile]::OpenRead($files[0].FullName)
try {
    if ($archive.Entries.Count -ne 3) { throw 'Expected three files' }
    foreach ($name in $paths) {
        $reader = [IO.StreamReader]::new($archive.GetEntry($name).Open())
        try { if ($reader.ReadToEnd() -ne $name) { throw $name } } finally { $reader.Dispose() }
    }
} finally { $archive.Dispose() }
