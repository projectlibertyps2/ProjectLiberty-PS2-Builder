# Compiles ProjectLibertyBuilder.exe with the C# compiler that comes with Windows. Everything goes inside the one .exe.
# Usage: powershell -ExecutionPolicy Bypass -File build.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$zip = Join-Path ([IO.Path]::GetTempPath()) "project-liberty-$PID.zip"
try {
    $z = [IO.Compression.ZipFile]::Open($zip, 'Create')
    foreach ($p in @(@('converter', ''), @('engine', 'ps2/'))) {
        $base = (Resolve-Path "$PSScriptRoot\$($p[0])").Path
        foreach ($f in Get-ChildItem $base -Recurse -File | Where-Object { $_.FullName -notmatch '__pycache__' }) {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, $f.FullName, $p[1] + $f.FullName.Substring($base.Length + 1).Replace('\', '/'), 'Optimal')
        }
    }
    $z.Dispose()
    & "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /optimize /platform:x64 "/out:$PSScriptRoot\ProjectLibertyBuilder.exe" "/win32icon:$PSScriptRoot\images\app.ico" "/win32manifest:$PSScriptRoot\source\app.manifest" "/resource:$zip,payload.zip" "/resource:$PSScriptRoot\images\header.png,header.png" /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Core.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll "$PSScriptRoot\source\ProjectLibertyBuilder.cs"
    if ($LASTEXITCODE) { throw 'csc failed' }
} finally { if (Test-Path $zip) { Remove-Item $zip } }
'ProjectLibertyBuilder.exe: {0:n1} MB' -f ((Get-Item "$PSScriptRoot\ProjectLibertyBuilder.exe").Length / 1MB)
