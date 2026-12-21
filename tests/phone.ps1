$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ('ProTaxi-test-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$layout = Join-Path $root 'WindowPhone.layout'
$builder = Join-Path $PSScriptRoot '../phone/Build-Phone.ps1'
$xml = @'
<?xml version="1.0" encoding="UTF-8"?>
<GUILayout><Window Name="Phone" Type="DefaultWindow">
 <Window Name="Phone/Ruber" Type="Frame">
  <Property Name="BackgroundColours" Value="tl:fa112233 tr:ff112233 bl:00112233 br:77112233"/>
  <Window name="Start" type="Button">
   <Property name="Text" value="Ruber"/>
   <Property name="NormalTextColour" value="AA1100BB"/>
   <Property name="Image" value="set:Phone image:Ruber"/>
   <Event name="Clicked" function="StartRuber"/>
  </Window>
 </Window>
 <Window name="CarGo" type="Button"><Property name="Text" value="CarGo"/></Window>
 <Window name="Other" type="Button"><Property name="NormalTextColour" value="FF112233"/></Window>
</Window></GUILayout>
'@
foreach ($bom in @($true,$false)) {
    [IO.File]::WriteAllText($layout,$xml,[Text.UTF8Encoding]::new($bom))
    $before = (Get-FileHash $layout).Hash
    $inspect = & $builder -Layout $layout -OutputDirectory $root -Inspect
    if ($inspect.Edits -ne 3 -or $inspect.Folder) { throw 'Bad edit plan' }
    $out = & $builder -Layout $layout -OutputDirectory $root
    $mod = Join-Path $out.Folder 'Mod/data/gui/Common/layouts/WindowPhone.layout'
    $backup = Join-Path $out.Folder 'Original/data/gui/Common/layouts/WindowPhone.layout'
    if ((Get-FileHash $layout).Hash -ne $before -or (Get-FileHash $backup).Hash -ne $before) { throw 'Backup mismatch' }
    if (([IO.File]::ReadAllBytes($mod)[0] -eq 239) -ne $bom) { throw 'Encoding mismatch' }
    [xml] $result = [IO.File]::ReadAllText($mod)
    $values = $result.SelectNodes('//@value | //@Value') | ForEach-Object { $_.Value }
    foreach ($v in @('tl:fa191B22 tr:ff191B22 bl:00191B22 br:77191B22','AAFFDA21','set:Phone image:Ruber','CarGo','FF112233')) {
        if ($v -notin $values) { throw "Missing $v" }
    }
    if ('Ruber' -in $values -or $result.SelectNodes('//Event[@function="StartRuber"]').Count -ne 1 -or
        $result.SelectNodes('//Window[@Name="Phone/Ruber"]').Count -ne 1) { throw 'Broken binding' }
}
foreach ($invalid in @('<GUILayout><Window name="CarGo"/></GUILayout>', '<bad/>', '<!DOCTYPE x><GUILayout/>', '<GUILayout>')) {
    [IO.File]::WriteAllText($layout,$invalid)
    $rejected = $false
    try { & $builder -Layout $layout -OutputDirectory $root } catch { $rejected = $true }
    if (-not $rejected) { throw 'Unsupported input must fail' }
}
if (@(Get-ChildItem $root -Directory).Count -ne 2) { throw 'Unexpected output' }
