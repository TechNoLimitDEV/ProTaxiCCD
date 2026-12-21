# Local CEGUI skin builder. No writes in the game directory.
[CmdletBinding()]
param(
    [string] $Layout,
    [string] $OutputDirectory = [Environment]::GetFolderPath('DesktopDirectory'),
    [switch] $Inspect
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if (-not $Layout) {
    Add-Type -AssemblyName System.Windows.Forms
    $dialog = New-Object System.Windows.Forms.OpenFileDialog
    $dialog.Title = 'Pro Taxi | Select data/gui/Common/layouts/WindowPhone.layout'
    $dialog.Filter = 'CCD phone|WindowPhone.layout'
    try {
        if ($dialog.ShowDialog() -ne 'OK') { return }
        $Layout = $dialog.FileName
    } finally { $dialog.Dispose() }
}
$file = Get-Item -LiteralPath $Layout
if ($file.Name -ine 'WindowPhone.layout' -or $file.Length -gt 4194304 -or $file.Length -eq 0) {
    throw 'Select the original WindowPhone.layout (monitor version, up to 4 MB).'
}
$bytes = [IO.File]::ReadAllBytes($file.FullName)
$doc = New-Object System.Xml.XmlDocument
$doc.PreserveWhitespace = $true
$doc.XmlResolver = $null
$settings = New-Object System.Xml.XmlReaderSettings
$settings.DtdProcessing = [Xml.DtdProcessing]::Prohibit
$settings.XmlResolver = $null
$stream = [IO.MemoryStream]::new($bytes, $false)
$reader = [Xml.XmlReader]::Create($stream, $settings)
try { $doc.Load($reader) } finally { $reader.Dispose(); $stream.Dispose() }
if ($doc.DocumentElement.LocalName -ine 'GUILayout') { throw 'Unsupported phone XML root.' }
function Read-Attribute($Element, [string]$Key) {
    foreach ($item in $Element.Attributes) {
        if ($item.LocalName -ieq $Key) { return $item }
    }
}
function Get-Colour([string]$Value, [string]$Rgb) {
    # Preserve opacity. Accept existing solid and CEGUI corner colours only.
    if ($Value -match '^[0-9a-f]{8}$') { return $Value.Substring(0,2) + $Rgb }
    if ($Value -match '^tl:[0-9a-f]{8}\s+tr:[0-9a-f]{8}\s+bl:[0-9a-f]{8}\s+br:[0-9a-f]{8}$') {
        return $Value -replace '(?i)([a-z]{2}:[0-9a-f]{2})[0-9a-f]{6}', ('${1}' + $Rgb)
    }
    return $Value
}
# Match a dedicated Ruber node, never rename the node, resource, ID, or event.
# A generic phone / shared passenger-cargo page cannot be safely reskinned.
$palette = @{
    'BackgroundColours'='191B22'; 'BackgroundColour'='191B22'
    'FrameColours'='FFDA21'; 'FrameColour'='FFDA21'
    'TextColours'='F1F2F5'; 'TextColour'='F1F2F5'
    'NormalTextColour'='FFDA21'; 'HoverTextColour'='FFFFFF'
    'PushedTextColour'='FFDA21'; 'DisabledTextColour'='999DA5'
}
$title = -join ([char[]]@(0x42F,0x43D,0x434,0x435,0x43A,0x441,32,0x422,0x430,0x43A,0x441,0x438))
$changes = New-Object 'System.Collections.Generic.List[string]'
$windows = $doc.SelectNodes("//*[local-name()='Window']")
$targets = 0
foreach ($window in $windows) {
    $branch = @()
    $cursor = $window
    while ($cursor -and $cursor.LocalName -eq 'Window') {
        $id = Read-Attribute $cursor 'name'
        if ($id) { $branch += $id.Value }
        $cursor = $cursor.ParentNode
    }
    $path = $branch -join '/'
    if ($path -match 'cargo|freight|truck|delivery') { continue }
    $props = $window.SelectNodes("./*[local-name()='Property']")
    $dedicated = $path -match 'ruber'
    $hasTitle = $false
    foreach ($prop in $props) {
        $k = Read-Attribute $prop 'name'
        $v = Read-Attribute $prop 'value'
        if ($k -and $v -and $k.Value -eq 'Text' -and $v.Value.Trim() -ieq 'Ruber') {
            $hasTitle = $true
        }
    }
    if (-not ($dedicated -or $hasTitle)) { continue }
    $targets++
    foreach ($prop in $props) {
        $k = Read-Attribute $prop 'name'
        $v = Read-Attribute $prop 'value'
        if (-not ($k -and $v)) { continue }
        $next = $v.Value
        if ($k.Value -eq 'Text' -and $v.Value.Trim() -ieq 'Ruber') {
            $next = $title
        } elseif ($palette.ContainsKey($k.Value)) {
            $next = Get-Colour $v.Value $palette[$k.Value]
        }
        if ($next -cne $v.Value) {
            $changes.Add(('{0} | {1}' -f $path,$k.Value))
            $v.Value = $next
        }
    }
}
$report = [PSCustomObject]@{
    Windows = $windows.Count
    Matched = $targets
    Edits = $changes.Count
    Properties = $changes.ToArray()
    Folder = $null
}
if ($Inspect) { return $report }
if ($changes.Count -eq 0) {
    throw 'No supported Ruber properties. No output written. Keep the original layout for inspection.'
}
if (-not (Test-Path -LiteralPath $OutputDirectory -PathType Container)) { throw 'Missing output directory.' }
$base = (Get-Item -LiteralPath $OutputDirectory).FullName
$folder = Join-Path $base ('ProTaxi-Phone-' + [guid]::NewGuid().ToString('N'))
$relative = 'data/gui/Common/layouts/WindowPhone.layout'
$backup = Join-Path (Join-Path $folder 'Original') $relative
$mod = Join-Path (Join-Path $folder 'Mod') $relative
# Match the original byte-order mark and declared encoding.
$utf8bom = $bytes.Length -ge 3 -and $bytes[0] -eq 239 -and $bytes[1] -eq 187 -and $bytes[2] -eq 191
$decl = $doc.FirstChild
$encoding = 'utf-8'
if ($decl -is [Xml.XmlDeclaration] -and $decl.Encoding) { $encoding = $decl.Encoding }
if ($encoding -notin @('utf-8','utf8') -or $bytes[0] -in @(254,255)) {
    throw 'Only UTF-8 layouts are supported. Original file unchanged.'
}
$writerSettings = New-Object System.Xml.XmlWriterSettings
$writerSettings.Encoding = [Text.UTF8Encoding]::new($utf8bom)
$writerSettings.OmitXmlDeclaration = -not ($decl -is [Xml.XmlDeclaration])
$writerSettings.NewLineHandling = [Xml.NewLineHandling]::None
$buffer = [IO.MemoryStream]::new()
$writer = [Xml.XmlWriter]::Create($buffer,$writerSettings)
try { $doc.Save($writer) } finally { $writer.Dispose() }
$result = $buffer.ToArray()
$buffer.Dispose()
[void][IO.Directory]::CreateDirectory((Split-Path $backup))
[void][IO.Directory]::CreateDirectory((Split-Path $mod))
[IO.File]::WriteAllBytes($backup,$bytes)
[IO.File]::WriteAllBytes($mod,$result)
$report.Folder = $folder
return $report
