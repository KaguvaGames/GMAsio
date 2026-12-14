# Build GMAsio (native DLL with CMake + the demo with Igor) on Windows and run the demo's unattended autotest.
# Run it inside the logged-in desktop session (run_task.ps1 does that from SSH). Output: <Work>\out.
#   powershell -ExecutionPolicy Bypass -File tools\windows\run_windows.ps1 [-Work C:\gmx\asio\work] [-BoostRoot C:\gmx\asio\boost]
param(
    [string]$Work = 'C:\gmx\asio\work',
    [string]$BoostRoot = 'C:\gmx\asio\boost',
    [int]$Seconds = 180,
    [int]$Runs = 1,   # more than 1: repeats the same build, to catch failures that come and go
    [switch]$NoAutotest
)
$ErrorActionPreference = 'Continue'
$repo = (Resolve-Path "$PSScriptRoot\..\..").Path
$src = "$repo\source\GMAsio_gml\extensions\GMAsio\source"
$out = "$Work\out"
New-Item -ItemType Directory -Force $Work, $out | Out-Null
Get-ChildItem $out -File -ErrorAction SilentlyContinue | Remove-Item -Force
$env:PATH = "C:\SDKs\tools\cmake-4.5.1-windows-x86_64\bin;C:\SDKs\tools\ninja;$env:PATH"

# --- native DLL (Visual Studio 2022 generator: the win-x64-release preset) ---
Push-Location $src
cmake --preset win-x64-release "-DBOOST_ROOT=$BoostRoot" *> "$out\cmake_configure.log"
$nativeOk = $LASTEXITCODE -eq 0
if ($nativeOk) { cmake --build --preset win-x64-release *> "$out\cmake_build.log"; $nativeOk = $LASTEXITCODE -eq 0 }
Pop-Location
if (-not $nativeOk) { 'NATIVE BUILD FAILED'; Select-String -Path "$out\cmake_build.log", "$out\cmake_configure.log" -Pattern 'error' | Select-Object -First 30 | ForEach-Object { $_.Line }; exit 1 }
$dll = "$repo\source\GMAsio_gml\extensions\GMAsio\GMAsio.dll"
"native ok: $((Get-Item $dll).Length) bytes"
$warn = @(Select-String -Path "$out\cmake_build.log" -Pattern 'warning C' | ForEach-Object { $_.Line } | Select-Object -Unique)
"compiler warnings: $($warn.Count)"; $warn | Select-Object -First 10

# --- demo with Igor (a fresh cache every run: a cached build can run stale GML) ---
$rtRoot = 'C:\ProgramData\GameMakerStudio2\Cache\runtimes'
$rt = (Get-ChildItem $rtRoot -Directory -Filter 'runtime-*' | Sort-Object { [version]($_.Name -replace 'runtime-', '') } -Descending | Select-Object -First 1).FullName
$igor = Join-Path $rt 'bin\igor\windows\x64\Igor.exe'
$runner = Join-Path $rt 'windows\x64\Runner.exe'
$uf = Get-ChildItem "$env:APPDATA\GameMakerStudio2" -Directory | Where-Object { Test-Path (Join-Path $_.FullName 'licence.plist') } | Select-Object -First 1
"runtime: $rt"
$copy = "$Work\project"
Remove-Item -Recurse -Force "$Work\cache", "$Work\temp", "$Work\bin", $copy -ErrorAction SilentlyContinue
# the project copy without the native build tree (Igor would package it)
robocopy "$repo\source\GMAsio_gml" $copy /MIR /XD out boost .git /NFL /NDL /NJH /NJS /NP | Out-Null
$bin = "$Work\bin"
New-Item -ItemType Directory -Force $bin | Out-Null
Push-Location $Work
& $igor -j=8 "--project=$copy\GMAsio.yyp" "--rp=$rt" "--uf=$($uf.FullName)" "--cache=$Work\cache" "--temp=$Work\temp" "--of=$bin\game.win" "--tf=$Work\game.zip" -r=VM -- windows PackageZip *> "$out\igor.log"
Pop-Location
if (-not (Test-Path "$Work\game.zip")) { 'COMPILE FAILED'; Select-String -Path "$out\igor.log" -Pattern 'error' | Select-Object -First 30 | ForEach-Object { $_.Line }; Get-Content "$out\igor.log" -Tail 25; exit 1 }
'build ok'
Expand-Archive "$Work\game.zip" -DestinationPath $bin -Force
Get-ChildItem $bin -Filter *.dll | ForEach-Object { "  bin: $($_.Name) $($_.Length)" }

# --- run ---
$save = Join-Path $env:LOCALAPPDATA 'GMAsio'
Get-ChildItem $save -Filter 'gmasio_autotest_*' -ErrorAction SilentlyContinue | Remove-Item -Force
$runArgs = "-game `"$bin\data.win`" -debugoutput `"$out\runner.log`""
if (-not $NoAutotest) { $env:GMASIO_AUTOTEST = '1'; $runArgs += ' -asio_autotest' }
for ($i = 1; $i -lt $Runs; $i++) {
    $p = Start-Process -FilePath $runner -ArgumentList $runArgs -WorkingDirectory $bin -PassThru
    if (-not $p.WaitForExit($Seconds * 1000)) { $p.Kill(); 'TIMEOUT' }
    "run ${i}:"; Select-String -Path "$save\gmasio_autotest_log.txt" -Pattern '^FAIL|^done pass' | ForEach-Object { '  ' + $_.Line }
}
$p = Start-Process -FilePath $runner -ArgumentList $runArgs -WorkingDirectory $bin -PassThru
if (-not $p.WaitForExit($Seconds * 1000)) { $p.Kill(); 'TIMEOUT' }
"exit code: $($p.ExitCode)"
Get-ChildItem $save -Filter 'gmasio_autotest_*' -ErrorAction SilentlyContinue | Copy-Item -Destination $out
'---- runner log (filtered)'
Select-String -Path "$out\runner.log" -Pattern 'ERROR|exception|unhandled|GMAsio demo\] .*error' | ForEach-Object { $_.Line } | Select-Object -First 40
'---- autotest log'
if (Test-Path "$out\gmasio_autotest_log.txt") { Get-Content "$out\gmasio_autotest_log.txt" } else { '(none)' }
