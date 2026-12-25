# PackMakerLite çıktı klasöründen bağımsız referans manifest üretir.
# Kullanım:
#   powershell -ExecutionPolicy Bypass -File tools\export_pml_manifest.ps1 -SourceDir "C:\PML_ref\root" -OutFile "C:\PML_ref\expected_manifest.json"
# Bu script PackMakerLite çalıştırmaz. Yalnızca mevcut çıktı klasörünü hashler.

param(
    [Parameter(Mandatory = $true)]
    [string]$SourceDir,
    [Parameter(Mandatory = $true)]
    [string]$OutFile
)

$ErrorActionPreference = "Stop"
if (-not (Test-Path -LiteralPath $SourceDir -PathType Container)) {
    throw "Kaynak klasör yok: $SourceDir"
}

$root = (Resolve-Path -LiteralPath $SourceDir).Path
$files = Get-ChildItem -LiteralPath $root -File -Recurse | Sort-Object FullName
$rows = New-Object System.Collections.Generic.List[object]
$i = 0
foreach ($f in $files) {
    $hash = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    $rel = $f.FullName.Substring($root.Length).TrimStart('\','/')
    $rows.Add([ordered]@{
        id = $i
        pml_name = $rel.Replace('\','/')
        size = [int64]$f.Length
        sha256 = $hash
    })
    $i++
}

$manifest = [ordered]@{
    source = "PackMakerLite output folder"
    independent = $true
    note = "Bu manifest PackMakerLite ciktisindan uretildi. FKGames okuyucu ciktisindan turetilmedi."
    file_count = $rows.Count
    files = $rows
}

$json = $manifest | ConvertTo-Json -Depth 6
$utf8 = New-Object System.Text.UTF8Encoding $false
[System.IO.File]::WriteAllText($OutFile, $json, $utf8)
Write-Host "files=$($rows.Count) out=$OutFile"
