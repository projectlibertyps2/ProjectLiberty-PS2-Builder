# Compiles the engine: engine\build.ps1 [-Ps2dev <toolchain folder>] [-Tests]
# Needs the PS2DEV toolchain (https://github.com/ps2dev/ps2dev), with ee, dvp and ps2sdk inside. Writes engine\out\LIBERTY.ELF and AUDSRV.IRX.
param([string]$Ps2dev = $env:PS2DEV, [string]$Out = "$PSScriptRoot\out", [switch]$Tests)
$ErrorActionPreference = 'Stop'
if (-not $Ps2dev -or -not (Test-Path "$Ps2dev\ps2sdk\ee\include")) { Write-Host 'PS2DEV toolchain not found. Set the PS2DEV variable or pass -Ps2dev <folder>.'; exit 2 }
$d = (Resolve-Path $Ps2dev).Path.Replace('\', '/'); $s = "$PSScriptRoot/src".Replace('\', '/')
New-Item -ItemType Directory -Force $Out, "$Out\obj" | Out-Null; $o = (Resolve-Path $Out).Path.Replace('\', '/')
$cc = "$d/ee/bin/mips64r5900el-ps2-elf-gcc"; $def = if ($Tests) { 'NADA_' } else { 'LEVE=_' }  # LEVE: the player's build, without the test scenes
$objs = foreach ($f in Get-ChildItem $s -Recurse -Filter *.c) {
    $obj = "$o/obj/$($f.BaseName).o"; Write-Host $f.Name
    & $cc -c -O2 -fno-strict-aliasing -G0 -ffast-math "-D$def" -D_EE -Wall -Wno-misleading-indentation "-I$s/core" "-I$d/ps2sdk/ee/include" "-I$d/ps2sdk/common/include" $f.FullName.Replace('\', '/') -o $obj
    if ($LASTEXITCODE) { throw "did not compile: $($f.Name)" }
    $obj
}
& "$d/dvp/bin/dvp-as" "$s/graphics/vu1.vsm" -o "$o/obj/vu1.o"; if ($LASTEXITCODE) { throw 'did not compile: vu1.vsm' }
# the linkfile of the SDK does not know .vutext
& "$d/ee/bin/mips64r5900el-ps2-elf-objcopy" --rename-section '.vutext=.data,alloc,load,data,contents' "$o/obj/vu1.o"
& $cc -G0 @objs "$o/obj/vu1.o" -o "$o/LIBERTY.ELF" "-T$d/ps2sdk/ee/startup/linkfile" "-L$d/ps2sdk/ee/lib" -leedebug -ldebug -lgraph -ldma -lpad -lmc -lcdvd -laudsrv -lm
if ($LASTEXITCODE) { throw 'did not link' }
& "$d/ee/bin/mips64r5900el-ps2-elf-strip" -s "$o/LIBERTY.ELF"
Copy-Item "$d/ps2sdk/iop/irx/audsrv.irx" "$o/AUDSRV.IRX" -Force
Write-Host "$o/LIBERTY.ELF  $([int]((Get-Item "$o/LIBERTY.ELF").Length / 1024)) KB"
