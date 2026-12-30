#!/bin/bash
# Prototipe ukuran dunia malam: tanjung, Tempuran, dan pohon dari kotak polos. Terpisah dari permainannya.
#   bash prototipe.sh            (main berdua. L menyalakan atau mematikan lampu halaman, Esc keluar)
#   bash prototipe.sh uji        (dijalankan sendiri, dengan foto di Saved/UjiMiring/dunia_*.png dan fps)
#   LAIN=-RdtGelap bash prototipe.sh uji   (tanpa lampu halaman)
# Lulus kalau dua orang bisa menunjuk arah rumah dan pohon tanpa ditanya dua kali. Hasilnya di baris RDT_TUNJUK pada Saved/Logs/Prototipe.log.
P="$(cygpath -m "$(cd "$(dirname "$0")/.." && pwd)")"
X="${UE:-/e/UE_5.9}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
export MSYS_NO_PATHCONV=1
PETA="/Engine/Maps/Entry?game=/Script/RumahDiTangan.RdtProtoMode"
if [ "$1" = uji ]; then
  timeout ${BATAS:-280} "$X" "$P/RumahDiTangan.uproject" "$PETA" -game -RdtDunia $LAIN -unattended -nosplash -nosound -stdout -abslog="$P/Saved/Logs/Prototipe.log" \
    -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen "-ExecCmds=t.MaxFPS 0, r.VSync 0" 2>&1 | grep -aoE "RDT_(HASIL|TUNJUK|LANGKAH|JATUH).*|Fatal error.*|Assertion failed.*"
else
  "$X" "$P/RumahDiTangan.uproject" "$PETA" -game $LAIN -nosplash -abslog="$P/Saved/Logs/Prototipe.log" -windowed -ResX=${LEBAR:-1600} -ResY=${TINGGI:-900} > /dev/null 2>&1
  grep -aoE "RDT_(HASIL|TUNJUK).*" "$P/Saved/Logs/Prototipe.log"
fi
