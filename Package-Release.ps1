param([Parameter(Mandatory=$true)][string]$Compiler)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$version = '0.9.1'
$dist = Join-Path $PSScriptRoot 'dist'
$stage = Join-Path $dist ('.stage-' + [Guid]::NewGuid().ToString('N'))
function Assert-X64PE([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    try {
        $reader = [IO.BinaryReader]::new($stream)
        if ($stream.Length -lt 64 -or $reader.ReadUInt16() -ne 0x5A4D) { throw "Not a PE file: $Path" }
        $stream.Position = 0x3c
        $offset = $reader.ReadInt32()
        if ($offset -lt 64 -or $offset -gt ($stream.Length - 26)) { throw "Invalid PE offset: $Path" }
        $stream.Position = $offset
        if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) { throw "Not an x64 PE file: $Path" }
        $stream.Position = $offset + 24
        if ($reader.ReadUInt16() -ne 0x20b) { throw "Not PE32+: $Path" }
    } finally { $stream.Dispose() }
}
try {
    $names = @('ETS2DarkModeApp.exe','ETS2DarkModeLauncher.exe','ETS2DarkMode.dll')
    foreach ($name in $names) { Assert-X64PE (Join-Path $PSScriptRoot "build\$name") }
    New-Item -ItemType Directory -Path $stage -Force | Out-Null
    & $Compiler "/O$stage" (Join-Path $PSScriptRoot 'installer\ETS2DarkMode.iss')
    if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed ($LASTEXITCODE)" }
    $setup = Join-Path $stage "ETS2DarkMode-Setup-v$version.exe"
    if (!(Test-Path -LiteralPath $setup -PathType Leaf)) { throw 'Installer output missing' }
    $portable = Join-Path $stage "ETS2DarkMode-Portable-v$version.zip"
    $paths = @($names | ForEach-Object { Join-Path $PSScriptRoot "build\$_" }) + @((Join-Path $PSScriptRoot 'config.ini'),(Join-Path $PSScriptRoot 'USER-GUIDE.txt'))
    Compress-Archive -LiteralPath $paths -DestinationPath $portable
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [IO.Compression.ZipFile]::OpenRead($portable)
    try {
        $actual = @($archive.Entries | ForEach-Object { $_.FullName } | Sort-Object)
        $expected = @($names + @('config.ini','USER-GUIDE.txt') | Sort-Object)
        if (Compare-Object $actual $expected) { throw 'Unexpected portable ZIP contents' }
    } finally { $archive.Dispose() }
    $manifest = Join-Path $stage 'SHA256SUMS.txt'
    @($setup,$portable) | ForEach-Object { $hash = Get-FileHash -LiteralPath $_ -Algorithm SHA256; "$($hash.Hash.ToLowerInvariant())  $([IO.Path]::GetFileName($_))" } | Set-Content -LiteralPath $manifest -Encoding ascii
    foreach ($file in @($setup,$portable,$manifest)) { Move-Item -LiteralPath $file -Destination (Join-Path $dist ([IO.Path]::GetFileName($file))) -Force }
    Write-Host 'Installer and portable archive built. SHA-256 checksums generated.'
} finally { if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force } }
