# Menjalankan uji dari awal sampai akhir dengan pemain otomatis.
# Contoh: .\uji_otomatis.ps1            (semua skenario, tanpa gambar, cepat)
#         .\uji_otomatis.ps1 -Gambar    (skenario "selesai" di layar 1920x1080, dengan tangkapan layar dan fps)
param([string]$Engine = 'E:\UE_5.9', [switch]$Gambar, [string[]]$Skenario = @('selesai', 'tabrak', 'jatuh', 'lompat', 'jepit', 'hiasan', 'ulang', 'tombol', 'stik'))
$Proyek = Join-Path (Split-Path $PSScriptRoot -Parent) 'RumahDiTangan.uproject'
$Exe = "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if ($Gambar) {
    $Mode = @('-windowed', '-ResX=1920', '-ResY=1080', '-ForceRes', '-ExecCmds=t.MaxFPS 0, r.VSync 0')
    if (-not $PSBoundParameters.ContainsKey('Skenario')) { $Skenario = @('selesai') }
} else {
    # Waktu dibuat tetap 60 fps dan dijalankan secepat mungkin.
    $Mode = @('-nullrhi', '-benchmark', '-fps=60')
}
$Gagal = 0
foreach ($S in $Skenario) {
    $Hasil = & $Exe $Proyek '-game' "-RdtAuto=$S" '-unattended' '-nosplash' '-nosound' '-stdout' "-log=RdtAuto_$S.log" @Mode |
        Select-String -Pattern 'RDT_HASIL|Fatal error|Assertion failed|Ensure condition' | ForEach-Object { $_.Line }
    if (-not $Hasil) { $Hasil = "RDT_HASIL|$S|GAGAL|tidak ada hasil" }
    $Hasil
    if (-not ($Hasil -match '\|LULUS\|')) { $Gagal++ }
}
exit $Gagal
