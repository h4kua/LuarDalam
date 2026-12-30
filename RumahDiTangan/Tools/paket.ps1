# Membuat game jadi yang bisa dibagikan: folder Paket/Windows, lalu Paket/GendongRumah-Windows.zip.
# Tutup Unreal Editor dulu. Pertama kali bisa setengah jam atau lebih, karena semua shader dibuat.
param([string]$Engine = 'E:\UE_5.9', [string]$Proyek = (Split-Path $PSScriptRoot -Parent), [string]$Keluar = (Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) 'Paket'))
if (-not (Test-Path 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Microsoft SDKs\NETFXSDK')) { $env:UE_SDKS_ROOT = Join-Path $PSScriptRoot 'autosdk' }
& "$Engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Proyek\RumahDiTangan.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -archive "-archivedirectory=$Keluar" -utf8output -unattended -nodebuginfo
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$Jadi = Join-Path $Keluar 'Windows'
# Yang dibuka pemain bernama sama dengan judul gamenya.
Move-Item (Join-Path $Jadi 'RumahDiTangan.exe') (Join-Path $Jadi 'GendongRumah.exe') -Force
Remove-Item (Join-Path $Jadi 'Manifest_*.txt')
# Nama lama dari paket sebelumnya tidak ikut dibagikan.
Remove-Item (Join-Path $Jadi 'LuarDalam.exe') -ErrorAction SilentlyContinue
$Zip = Join-Path $Keluar 'GendongRumah-Windows.zip'
if (Test-Path $Zip) { Remove-Item $Zip }
& "$env:SystemRoot\System32\tar.exe" -a -c -f $Zip -C $Jadi .
exit $LASTEXITCODE
