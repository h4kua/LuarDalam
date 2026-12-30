#!/bin/bash
# Menjalankan skrip impor tanpa membuka jendela editor. Contoh: bash impor.sh model.py
# PROYEK dipakai kalau editor pemilik sedang membuka proyek aslinya: impornya ke salinan, lalu Content-nya disalin.
P="${PROYEK:-$(cygpath -m "$(cd "$(dirname "$0")/.." && pwd)")}"
export MSYS_NO_PATHCONV=1
# Bahan butuh perender buat dikompilasi: PERENDER=1 bash impor.sh bayang.py
CARA=("-ExecutePythonScript=$P/Tools/unreal/$1" -nullrhi)
[ -n "$PERENDER" ] && CARA=(-run=pythonscript "-script=$P/Tools/unreal/$1" -AllowCommandletRendering)
timeout ${BATAS:-580} "${UE:-/e/UE_5.9}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/RumahDiTangan.uproject" "${CARA[@]}" -unattended -nosplash -nosound -stdout "-abslog=$P/Saved/Logs/Impor.log" 2>&1 |
  grep -aE "LogPython" | grep -avE "externally referenced|LogInit" | tail -${BARIS:-40}
echo TUTUP
