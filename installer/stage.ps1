# Collects what the QCF setup installs into installer\stage:
# the Release build (exe, DLLs, Qt plugins, examples) without build
# leftovers, plus the MSVC runtime DLLs next to the exe (app-local, so
# no vc_redist and no administrator rights are needed).
param(
    [string]$Release = "$PSScriptRoot\..\QCF\QCF\x64\Release",
    [string]$Redist  = "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC\14.52.37025\x64\Microsoft.VC145.CRT"
)
$ErrorActionPreference = "Stop"
$stage = Join-Path $PSScriptRoot "stage"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory $stage | Out-Null

Copy-Item (Join-Path $Release "QCF.exe") $stage
Get-ChildItem $Release -File -Filter *.dll | Copy-Item -Destination $stage
# Qt plugin folders (windeployqt) and the examples.
$skip = @("QCF.tlog")
Get-ChildItem $Release -Directory | Where-Object { $skip -notcontains $_.Name } |
    ForEach-Object { Copy-Item $_.FullName (Join-Path $stage $_.Name) -Recurse }
# MSVC runtime, app-local.
foreach ($dll in "msvcp140.dll","msvcp140_1.dll","msvcp140_2.dll","msvcp140_atomic_wait.dll",
                 "msvcp140_codecvt_ids.dll","vcruntime140.dll","vcruntime140_1.dll","concrt140.dll")
{
    Copy-Item (Join-Path $Redist $dll) $stage
}
$files = Get-ChildItem $stage -Recurse -File
"{0} files, {1:N1} MB" -f $files.Count, (($files | Measure-Object Length -Sum).Sum / 1MB)
