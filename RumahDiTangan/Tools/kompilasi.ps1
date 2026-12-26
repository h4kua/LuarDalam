# Mengompilasi proyek untuk Unreal Editor. Tutup Unreal Editor sebelum menjalankan skrip ini.
param([string]$Engine = 'E:\UE_5.9')
$Proyek = Split-Path $PSScriptRoot -Parent
$NetFx = Test-Path 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Microsoft SDKs\NETFXSDK'
if (-not $NetFx) { $env:UE_SDKS_ROOT = Join-Path $PSScriptRoot 'autosdk' }
& "$Engine\Engine\Build\BatchFiles\Build.bat" RumahDiTanganEditor Win64 Development "-Project=$Proyek\RumahDiTangan.uproject" -WaitMutex -NoHotReloadFromIDE
exit $LASTEXITCODE
