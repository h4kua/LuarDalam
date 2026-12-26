# Dijalankan sekali sesudah mengunduh repo. Menyalin karakter contoh milik Epic dari folder Unreal, lalu mengompilasi.
param([string]$Engine = 'E:\UE_5.9')
$Asal = Join-Path $Engine 'Templates\TemplateResources\High\Characters\Content\Mannequins'
$Tujuan = Join-Path $PSScriptRoot 'RumahDiTangan\Content\Characters\Mannequins'
if (-not (Test-Path $Asal)) {
    Write-Error "Tidak ketemu: $Asal. Pasang Unreal Engine 5.9, lalu jalankan: .\siapkan.ps1 -Engine 'folder Unreal'"
    exit 1
}
if (-not (Test-Path $Tujuan)) { Copy-Item $Asal $Tujuan -Recurse }
& (Join-Path $PSScriptRoot 'RumahDiTangan\Tools\kompilasi.ps1') -Engine $Engine
exit $LASTEXITCODE
